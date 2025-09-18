use anyhow::{Result, Context};
use clap::Parser;
use log::{info, warn, error};
use opencv::{
    core::{Mat, Point, Scalar, Vector},
    imgcodecs,
    imgproc::{self, INTER_LINEAR},
    prelude::*,
    videoio::{self, VideoCapture, VideoWriter},
};
use ort::{Environment, ExecutionProvider, Session, SessionBuilder, Value};
use serde::{Deserialize, Serialize};
use std::path::PathBuf;
use std::sync::Arc;
use tokio::time::Instant;

#[derive(Parser)]
#[command(name = "vehicle-counter")]
#[command(about = "High-performance vehicle detection and counting in Rust")]
struct Args {
    /// Input video file
    #[arg(short, long)]
    input: PathBuf,
    
    /// ONNX model file
    #[arg(short, long)]
    model: PathBuf,
    
    /// Output video file (optional)
    #[arg(short, long)]
    output: Option<PathBuf>,
    
    /// Confidence threshold
    #[arg(short, long, default_value = "0.5")]
    confidence: f32,
    
    /// NMS threshold
    #[arg(short, long, default_value = "0.4")]
    nms: f32,
    
    /// Configuration file
    #[arg(short = 'g', long, default_value = "config.toml")]
    config: PathBuf,
}

#[derive(Debug, Serialize, Deserialize)]
struct Config {
    video: VideoConfig,
    model: ModelConfig,
    detection: DetectionConfig,
    roi: RoiConfig,
    counting_line: CountingLineConfig,
    display: DisplayConfig,
    performance: PerformanceConfig,
}

#[derive(Debug, Serialize, Deserialize)]
struct VideoConfig {
    skip_frames: i32,
    resize_width: i32,
    resize_height: i32,
}

#[derive(Debug, Serialize, Deserialize)]
struct ModelConfig {
    confidence_threshold: f32,
    nms_threshold: f32,
    input_size: i32,
}

#[derive(Debug, Serialize, Deserialize)]
struct DetectionConfig {
    vehicle_classes: Vec<i32>,
}

#[derive(Debug, Serialize, Deserialize)]
struct RoiConfig {
    enabled: bool,
    coordinates: Vec<[i32; 2]>,
}

#[derive(Debug, Serialize, Deserialize)]
struct CountingLineConfig {
    enabled: bool,
    start_point: [i32; 2],
    end_point: [i32; 2],
}

#[derive(Debug, Serialize, Deserialize)]
struct DisplayConfig {
    show_preview: bool,
    preview_width: i32,
    preview_height: i32,
}

#[derive(Debug, Serialize, Deserialize)]
struct PerformanceConfig {
    use_gpu: bool,
    batch_size: i32,
    num_threads: i32,
}

#[derive(Debug, Clone)]
struct Detection {
    bbox: [f32; 4], // x1, y1, x2, y2
    confidence: f32,
    class_id: i32,
}

#[derive(Debug)]
struct VehicleCounter {
    session: Session,
    config: Config,
    vehicle_count: i32,
    frame_count: i32,
    roi_mask: Option<Mat>,
}

impl Default for Config {
    fn default() -> Self {
        Config {
            video: VideoConfig {
                skip_frames: 1,
                resize_width: 1280,
                resize_height: 720,
            },
            model: ModelConfig {
                confidence_threshold: 0.5,
                nms_threshold: 0.4,
                input_size: 640,
            },
            detection: DetectionConfig {
                vehicle_classes: vec![2, 3, 5, 6, 7, 8], // car, motorcycle, airplane, bus, train, truck
            },
            roi: RoiConfig {
                enabled: false,
                coordinates: vec![],
            },
            counting_line: CountingLineConfig {
                enabled: true,
                start_point: [0, 400],
                end_point: [1920, 400],
            },
            display: DisplayConfig {
                show_preview: true,
                preview_width: 1024,
                preview_height: 768,
            },
            performance: PerformanceConfig {
                use_gpu: true,
                batch_size: 1,
                num_threads: 4,
            },
        }
    }
}

impl VehicleCounter {
    fn new(model_path: &PathBuf, config: Config) -> Result<Self> {
        info!("Initializing ONNX Runtime environment");
        
        // Initialize ONNX Runtime
        let environment = Arc::new(Environment::builder()
            .with_name("vehicle_detection")
            .build()?);

        // Configure execution providers
        let mut session_builder = SessionBuilder::new(&environment)?;
        
        if config.performance.use_gpu {
            session_builder = session_builder.with_execution_providers([ExecutionProvider::CUDA(Default::default())])?;
            info!("Using CUDA execution provider");
        } else {
            info!("Using CPU execution provider");
        }

        // Set number of threads
        session_builder = session_builder.with_intra_threads(config.performance.num_threads)?;

        // Load model
        info!("Loading ONNX model: {:?}", model_path);
        let session = session_builder.with_model_from_file(model_path)?;
        
        info!("Model loaded successfully");

        Ok(VehicleCounter {
            session,
            config,
            vehicle_count: 0,
            frame_count: 0,
            roi_mask: None,
        })
    }

    fn preprocess_frame(&self, frame: &Mat) -> Result<Value> {
        let mut resized = Mat::default();
        let size = opencv::core::Size::new(self.config.model.input_size, self.config.model.input_size);
        
        imgproc::resize(frame, &mut resized, size, 0.0, 0.0, INTER_LINEAR)?;
        
        // Convert BGR to RGB
        let mut rgb = Mat::default();
        imgproc::cvt_color(&resized, &mut rgb, imgproc::COLOR_BGR2RGB, 0)?;
        
        // Normalize to [0, 1]
        let mut normalized = Mat::default();
        rgb.convert_to(&mut normalized, opencv::core::CV_32F, 1.0 / 255.0, 0.0)?;
        
        // Convert to NCHW format
        let height = normalized.rows();
        let width = normalized.cols();
        let channels = normalized.channels();
        
        let mut input_tensor = vec![0.0f32; (1 * channels * height * width) as usize];
        
        // Copy data in NCHW format
        for c in 0..channels {
            for h in 0..height {
                for w in 0..width {
                    let idx = (c * height * width + h * width + w) as usize;
                    let pixel_value: f32 = *normalized.at_2d::<opencv::core::Vec3f>(h, w)?[c as usize];
                    input_tensor[idx] = pixel_value;
                }
            }
        }
        
        let input_shape = vec![1i64, channels as i64, height as i64, width as i64];
        Ok(Value::from_array(([1, channels as usize, height as usize, width as usize], input_tensor))?)
    }

    fn postprocess_outputs(&self, outputs: Vec<Value>, frame_size: (i32, i32)) -> Result<Vec<Detection>> {
        let output = &outputs[0];
        let output_array = output.try_extract::<f32>()?;
        let output_shape = output.shape()?;
        
        let mut detections = Vec::new();
        
        // YOLO output format: [batch, 84, 8400] where 84 = 4 (bbox) + 80 (classes)
        if output_shape.len() == 3 && output_shape[2] > 0 {
            let num_detections = output_shape[2];
            
            for i in 0..num_detections {
                // Extract bbox and confidence
                let x_center = output_array.view()[[0, 0, i]];
                let y_center = output_array.view()[[0, 1, i]];
                let width = output_array.view()[[0, 2, i]];
                let height = output_array.view()[[0, 3, i]];
                
                // Find best class
                let mut max_conf = 0.0f32;
                let mut best_class = 0i32;
                
                for class_idx in 0..80 {
                    let conf = output_array.view()[[0, 4 + class_idx, i]];
                    if conf > max_conf {
                        max_conf = conf;
                        best_class = class_idx as i32;
                    }
                }
                
                // Check if it's a vehicle class and confidence threshold
                if self.config.detection.vehicle_classes.contains(&best_class) 
                    && max_conf > self.config.model.confidence_threshold {
                    
                    // Convert to absolute coordinates
                    let scale_x = frame_size.0 as f32 / self.config.model.input_size as f32;
                    let scale_y = frame_size.1 as f32 / self.config.model.input_size as f32;
                    
                    let x1 = (x_center - width / 2.0) * scale_x;
                    let y1 = (y_center - height / 2.0) * scale_y;
                    let x2 = (x_center + width / 2.0) * scale_x;
                    let y2 = (y_center + height / 2.0) * scale_y;
                    
                    detections.push(Detection {
                        bbox: [x1, y1, x2, y2],
                        confidence: max_conf,
                        class_id: best_class,
                    });
                }
            }
        }
        
        // Apply NMS
        Ok(self.apply_nms(detections))
    }

    fn apply_nms(&self, mut detections: Vec<Detection>) -> Vec<Detection> {
        // Sort by confidence (descending)
        detections.sort_by(|a, b| b.confidence.partial_cmp(&a.confidence).unwrap());
        
        let mut keep = Vec::new();
        
        while !detections.is_empty() {
            let current = detections.remove(0);
            keep.push(current.clone());
            
            detections.retain(|det| {
                let iou = self.calculate_iou(&current.bbox, &det.bbox);
                iou < self.config.model.nms_threshold
            });
        }
        
        keep
    }

    fn calculate_iou(&self, box1: &[f32; 4], box2: &[f32; 4]) -> f32 {
        let x1 = box1[0].max(box2[0]);
        let y1 = box1[1].max(box2[1]);
        let x2 = box1[2].min(box2[2]);
        let y2 = box1[3].min(box2[3]);
        
        if x2 <= x1 || y2 <= y1 {
            return 0.0;
        }
        
        let intersection = (x2 - x1) * (y2 - y1);
        let area1 = (box1[2] - box1[0]) * (box1[3] - box1[1]);
        let area2 = (box2[2] - box2[0]) * (box2[3] - box2[1]);
        let union = area1 + area2 - intersection;
        
        intersection / union
    }

    fn detect_frame(&mut self, frame: &Mat) -> Result<Vec<Detection>> {
        let input_tensor = self.preprocess_frame(frame)?;
        let outputs = self.session.run(vec![input_tensor])?;
        
        let frame_size = (frame.cols(), frame.rows());
        self.postprocess_outputs(outputs, frame_size)
    }

    fn crosses_counting_line(&self, detection: &Detection) -> bool {
        if !self.config.counting_line.enabled {
            return false;
        }
        
        let center_x = (detection.bbox[0] + detection.bbox[2]) / 2.0;
        let center_y = (detection.bbox[1] + detection.bbox[3]) / 2.0;
        
        let line_y = self.config.counting_line.start_point[1] as f32;
        (center_y - line_y).abs() < 20.0
    }

    fn draw_detections(&self, frame: &mut Mat, detections: &[Detection]) -> Result<()> {
        for detection in detections {
            let bbox = &detection.bbox;
            let p1 = Point::new(bbox[0] as i32, bbox[1] as i32);
            let p2 = Point::new(bbox[2] as i32, bbox[3] as i32);
            
            // Draw bounding box
            imgproc::rectangle(frame, opencv::core::Rect::from_points(p1, p2), 
                              Scalar::new(0.0, 255.0, 0.0, 0.0), 2, 8, 0)?;
            
            // Draw label
            let label = format!("Vehicle {:.2}", detection.confidence);
            imgproc::put_text(frame, &label, Point::new(bbox[0] as i32, bbox[1] as i32 - 10),
                             imgproc::FONT_HERSHEY_SIMPLEX, 0.5, Scalar::new(255.0, 255.0, 255.0, 0.0), 2, 8, false)?;
        }
        
        // Draw counting line
        if self.config.counting_line.enabled {
            let start = Point::new(self.config.counting_line.start_point[0], 
                                  self.config.counting_line.start_point[1]);
            let end = Point::new(self.config.counting_line.end_point[0], 
                                self.config.counting_line.end_point[1]);
            
            imgproc::line(frame, start, end, Scalar::new(0.0, 0.0, 255.0, 0.0), 3, 8, 0)?;
        }
        
        // Draw vehicle count
        let count_text = format!("Vehicles: {}", self.vehicle_count);
        imgproc::put_text(frame, &count_text, Point::new(10, 30),
                         imgproc::FONT_HERSHEY_SIMPLEX, 1.0, Scalar::new(255.0, 255.0, 255.0, 0.0), 2, 8, false)?;
        
        Ok(())
    }

    async fn process_video(&mut self, input_path: &PathBuf, output_path: &Option<PathBuf>) -> Result<()> {
        info!("Opening video: {:?}", input_path);
        
        let mut cap = VideoCapture::from_file(&input_path.to_string_lossy(), videoio::CAP_ANY)?;
        if !cap.is_opened()? {
            return Err(anyhow::anyhow!("Failed to open video file"));
        }
        
        let fps = cap.get(videoio::CAP_PROP_FPS)?;
        let width = cap.get(videoio::CAP_PROP_FRAME_WIDTH)? as i32;
        let height = cap.get(videoio::CAP_PROP_FRAME_HEIGHT)? as i32;
        let total_frames = cap.get(videoio::CAP_PROP_FRAME_COUNT)? as i32;
        
        info!("Video properties: {}x{} @ {}fps, {} frames", width, height, fps, total_frames);
        
        // Setup output video if specified
        let mut writer: Option<VideoWriter> = None;
        if let Some(output) = output_path {
            let fourcc = VideoWriter::fourcc('m' as i8, 'p' as i8, '4' as i8, 'v' as i8)?;
            let mut out = VideoWriter::new(&output.to_string_lossy(), fourcc, fps, 
                                          opencv::core::Size::new(width, height), true)?;
            if out.is_opened()? {
                writer = Some(out);
                info!("Output video: {:?}", output);
            }
        }
        
        let start_time = Instant::now();
        let mut frame_idx = 0;
        
        info!("Starting video processing...");
        
        loop {
            let mut frame = Mat::default();
            let ret = cap.read(&mut frame)?;
            
            if !ret || frame.empty() {
                break;
            }
            
            // Skip frames if configured
            if frame_idx % self.config.video.skip_frames != 0 {
                frame_idx += 1;
                continue;
            }
            
            self.frame_count += 1;
            
            // Detect vehicles
            let detections = self.detect_frame(&frame)?;
            
            // Count vehicles crossing line
            let new_vehicles = detections.iter()
                .filter(|det| self.crosses_counting_line(det))
                .count() as i32;
            self.vehicle_count += new_vehicles;
            
            // Draw overlays
            let mut output_frame = frame.clone();
            self.draw_detections(&mut output_frame, &detections)?;
            
            // Write output frame
            if let Some(ref mut writer) = writer {
                writer.write(&output_frame)?;
            }
            
            // Progress report
            if self.frame_count % (fps as i32 * 2) == 0 {
                let elapsed = start_time.elapsed().as_secs_f32();
                let progress = frame_idx as f32 / total_frames as f32 * 100.0;
                info!("Progress: {:.1}% - Frame {} - {:.1}s - {} vehicles", 
                      progress, self.frame_count, elapsed, self.vehicle_count);
            }
            
            frame_idx += 1;
        }
        
        let total_time = start_time.elapsed().as_secs_f32();
        let avg_fps = self.frame_count as f32 / total_time;
        
        info!("Processing completed!");
        info!("Total vehicles detected: {}", self.vehicle_count);
        info!("Average FPS: {:.2}", avg_fps);
        info!("Total processing time: {:.2}s", total_time);
        
        Ok(())
    }
}

fn load_config(config_path: &PathBuf) -> Result<Config> {
    if config_path.exists() {
        let config_str = std::fs::read_to_string(config_path)?;
        Ok(toml::from_str(&config_str)?)
    } else {
        warn!("Config file not found, using defaults");
        Ok(Config::default())
    }
}

#[tokio::main]
async fn main() -> Result<()> {
    env_logger::init();
    
    let args = Args::parse();
    
    info!("Vehicle Detection Counter - Rust Version");
    info!("Input: {:?}", args.input);
    info!("Model: {:?}", args.model);
    
    // Load configuration
    let config = load_config(&args.config)
        .context("Failed to load configuration")?;
    
    // Create vehicle counter
    let mut counter = VehicleCounter::new(&args.model, config)
        .context("Failed to initialize vehicle counter")?;
    
    // Process video
    counter.process_video(&args.input, &args.output).await
        .context("Failed to process video")?;
    
    Ok(())
}