package main

import (
	"encoding/json"
	"flag"
	"fmt"
	"image"
	"image/color"
	"log"
	"os"
	"time"

	"gocv.io/x/gocv"
)

type Config struct {
	Video        VideoConfig        `json:"video"`
	Model        ModelConfig        `json:"model"`
	Detection    DetectionConfig    `json:"detection"`
	CountingLine CountingLineConfig `json:"counting_line"`
	Display      DisplayConfig      `json:"display"`
}

type VideoConfig struct {
	SkipFrames   int `json:"skip_frames"`
	ResizeWidth  int `json:"resize_width"`
	ResizeHeight int `json:"resize_height"`
}

type ModelConfig struct {
	ConfidenceThreshold float32 `json:"confidence_threshold"`
	NMSThreshold        float32 `json:"nms_threshold"`
}

type DetectionConfig struct {
	VehicleClasses []int `json:"vehicle_classes"`
}

type CountingLineConfig struct {
	Enabled    bool   `json:"enabled"`
	StartPoint [2]int `json:"start_point"`
	EndPoint   [2]int `json:"end_point"`
}

type DisplayConfig struct {
	ShowPreview bool `json:"show_preview"`
	ShowFPS     bool `json:"show_fps"`
	ShowCount   bool `json:"show_count"`
}

type Detection struct {
	BBox       [4]float32 `json:"bbox"`
	Confidence float32    `json:"confidence"`
	ClassID    int        `json:"class_id"`
}

type VehicleCounter struct {
	config       Config
	net          *gocv.Net
	vehicleCount int
	frameCount   int
}

func NewVehicleCounter(modelPath string, config Config) (*VehicleCounter, error) {
	// Load YOLO model (OpenCV DNN)
	net := gocv.ReadNet(modelPath, "")
	if net.Empty() {
		return nil, fmt.Errorf("failed to load model: %s", modelPath)
	}

	// Set backend (prefer CUDA if available)
	net.SetPreferableBackend(gocv.NetBackendOpenCV)
	net.SetPreferableTarget(gocv.NetTargetCPU)

	log.Printf("Model loaded successfully: %s", modelPath)

	return &VehicleCounter{
		config:       config,
		net:          &net,
		vehicleCount: 0,
		frameCount:   0,
	}, nil
}

func (vc *VehicleCounter) detectFrame(frame *gocv.Mat) []Detection {
	// Preprocess frame
	blob := gocv.BlobFromImage(*frame, 1.0/255.0, image.Pt(640, 640), gocv.NewScalar(0, 0, 0, 0), true, false, gocv.MatTypeCV32F)
	defer blob.Close()

	// Set input
	vc.net.SetInput(blob, "")

	// Forward pass
	outputs := vc.net.Forward("")
	defer outputs.Close()

	var detections []Detection

	// Process outputs (simplified YOLO parsing)
	rows := outputs.Rows()
	cols := outputs.Cols()

	for i := 0; i < rows; i++ {
		confidence := outputs.GetFloatAt(i, 4)
		if confidence > vc.config.Model.ConfidenceThreshold {
			// Get class scores
			maxScore := float32(0)
			classID := -1
			for j := 5; j < cols; j++ {
				score := outputs.GetFloatAt(i, j)
				if score > maxScore {
					maxScore = score
					classID = j - 5
				}
			}

			// Check if it's a vehicle class
			isVehicle := false
			for _, vehicleClass := range vc.config.Detection.VehicleClasses {
				if classID == vehicleClass {
					isVehicle = true
					break
				}
			}

			if isVehicle && maxScore > vc.config.Model.ConfidenceThreshold {
				// Extract bbox
				centerX := outputs.GetFloatAt(i, 0)
				centerY := outputs.GetFloatAt(i, 1)
				width := outputs.GetFloatAt(i, 2)
				height := outputs.GetFloatAt(i, 3)

				// Convert to absolute coordinates
				frameWidth := float32(frame.Cols())
				frameHeight := float32(frame.Rows())

				x1 := (centerX - width/2) * frameWidth
				y1 := (centerY - height/2) * frameHeight
				x2 := (centerX + width/2) * frameWidth
				y2 := (centerY + height/2) * frameHeight

				detections = append(detections, Detection{
					BBox:       [4]float32{x1, y1, x2, y2},
					Confidence: maxScore,
					ClassID:    classID,
				})
			}
		}
	}

	return detections
}

func (vc *VehicleCounter) crossesCountingLine(detection Detection) bool {
	if !vc.config.CountingLine.Enabled {
		return false
	}

	centerX := (detection.BBox[0] + detection.BBox[2]) / 2
	centerY := (detection.BBox[1] + detection.BBox[3]) / 2

	lineY := float32(vc.config.CountingLine.StartPoint[1])
	return abs(centerY-lineY) < 20.0
}

func (vc *VehicleCounter) drawDetections(frame *gocv.Mat, detections []Detection) {
	for _, detection := range detections {
		bbox := detection.BBox
		// Draw bounding box
		rect := image.Rect(int(bbox[0]), int(bbox[1]), int(bbox[2]), int(bbox[3]))
		gocv.Rectangle(frame, rect, color.RGBA{0, 255, 0, 0}, 2)

		// Draw label
		label := fmt.Sprintf("Vehicle %.2f", detection.Confidence)
		gocv.PutText(frame, label, image.Pt(int(bbox[0]), int(bbox[1])-10),
			gocv.FontHersheySimplex, 0.5, color.RGBA{255, 255, 255, 0}, 2)
	}

	// Draw counting line
	if vc.config.CountingLine.Enabled {
		start := image.Pt(vc.config.CountingLine.StartPoint[0], vc.config.CountingLine.StartPoint[1])
		end := image.Pt(vc.config.CountingLine.EndPoint[0], vc.config.CountingLine.EndPoint[1])
		gocv.Line(frame, start, end, color.RGBA{0, 0, 255, 0}, 3)
	}

	// Draw vehicle count
	countText := fmt.Sprintf("Vehicles: %d", vc.vehicleCount)
	gocv.PutText(frame, countText, image.Pt(10, 30),
		gocv.FontHersheySimplex, 1.0, color.RGBA{255, 255, 255, 0}, 2)
}

func (vc *VehicleCounter) processVideo(inputPath, outputPath string) error {
	// Open video
	video, err := gocv.VideoCaptureFile(inputPath)
	if err != nil {
		return fmt.Errorf("failed to open video: %v", err)
	}
	defer video.Close()

	fps := video.Get(gocv.VideoCaptureFPS)
	width := int(video.Get(gocv.VideoCaptureFrameWidth))
	height := int(video.Get(gocv.VideoCaptureFrameHeight))

	log.Printf("Video: %dx%d @ %.2ffps", width, height, fps)

	// Setup output video if specified
	var writer *gocv.VideoWriter
	if outputPath != "" {
		writer, err = gocv.VideoWriterFile(outputPath, "mp4v", fps, width, height, true)
		if err != nil {
			log.Printf("Warning: failed to create output video: %v", err)
		} else {
			defer writer.Close()
		}
	}

	// Setup window if preview enabled
	var window *gocv.Window
	if vc.config.Display.ShowPreview {
		window = gocv.NewWindow("Vehicle Detection - Go")
		defer window.Close()
	}

	frame := gocv.NewMat()
	defer frame.Close()

	startTime := time.Now()
	frameIdx := 0

	log.Println("Starting video processing...")

	for {
		if ok := video.Read(&frame); !ok {
			break
		}

		if frame.Empty() {
			break
		}

		// Skip frames if configured
		if frameIdx%vc.config.Video.SkipFrames != 0 {
			frameIdx++
			continue
		}

		vc.frameCount++

		// Resize if configured
		if vc.config.Video.ResizeWidth > 0 && vc.config.Video.ResizeHeight > 0 {
			gocv.Resize(frame, &frame, image.Pt(vc.config.Video.ResizeWidth, vc.config.Video.ResizeHeight), 0, 0, gocv.InterpolationLinear)
		}

		// Detect vehicles
		detections := vc.detectFrame(&frame)

		// Count vehicles crossing line
		newVehicles := 0
		for _, detection := range detections {
			if vc.crossesCountingLine(detection) {
				newVehicles++
			}
		}
		vc.vehicleCount += newVehicles

		// Draw overlays
		vc.drawDetections(&frame, detections)

		// Write output frame
		if writer != nil {
			writer.Write(frame)
		}

		// Show preview
		if window != nil {
			window.IMShow(frame)
			if window.WaitKey(1) == 27 { // ESC key
				break
			}
		}

		// Progress report
		if vc.frameCount%int(fps*2) == 0 {
			elapsed := time.Since(startTime).Seconds()
			log.Printf("Progress: Frame %d - %.1fs - %d vehicles", vc.frameCount, elapsed, vc.vehicleCount)
		}

		frameIdx++
	}

	totalTime := time.Since(startTime).Seconds()
	avgFPS := float64(vc.frameCount) / totalTime

	log.Printf("Processing completed!")
	log.Printf("Total vehicles detected: %d", vc.vehicleCount)
	log.Printf("Average FPS: %.2f", avgFPS)
	log.Printf("Total processing time: %.2fs", totalTime)

	return nil
}

func abs(x float32) float32 {
	if x < 0 {
		return -x
	}
	return x
}

func loadConfig(configPath string) Config {
	// Default configuration
	config := Config{
		Video: VideoConfig{
			SkipFrames:   1,
			ResizeWidth:  1280,
			ResizeHeight: 720,
		},
		Model: ModelConfig{
			ConfidenceThreshold: 0.5,
			NMSThreshold:        0.4,
		},
		Detection: DetectionConfig{
			VehicleClasses: []int{2, 3, 5, 6, 7, 8}, // car, motorcycle, airplane, bus, train, truck
		},
		CountingLine: CountingLineConfig{
			Enabled:    true,
			StartPoint: [2]int{0, 400},
			EndPoint:   [2]int{1920, 400},
		},
		Display: DisplayConfig{
			ShowPreview: false, // Disabled for headless operation
			ShowFPS:     true,
			ShowCount:   true,
		},
	}

	// Try to load from file
	if configPath != "" {
		if data, err := os.ReadFile(configPath); err == nil {
			json.Unmarshal(data, &config)
		}
	}

	return config
}

func main() {
	var (
		inputPath  = flag.String("input", "", "Input video file (required)")
		modelPath  = flag.String("model", "", "ONNX model file (required)")
		outputPath = flag.String("output", "", "Output video file (optional)")
		configPath = flag.String("config", "", "Configuration file (optional)")
	)
	flag.Parse()

	if *inputPath == "" || *modelPath == "" {
		fmt.Println("Usage: vehicle_counter -input video.mp4 -model model.onnx [-output output.mp4] [-config config.json]")
		flag.PrintDefaults()
		os.Exit(1)
	}

	// Check if files exist
	if _, err := os.Stat(*inputPath); os.IsNotExist(err) {
		log.Fatalf("Input video not found: %s", *inputPath)
	}

	if _, err := os.Stat(*modelPath); os.IsNotExist(err) {
		log.Fatalf("Model file not found: %s", *modelPath)
	}

	log.Println("Vehicle Detection Counter - Go Version")
	log.Printf("Input: %s", *inputPath)
	log.Printf("Model: %s", *modelPath)

	// Load configuration
	config := loadConfig(*configPath)

	// Create vehicle counter
	counter, err := NewVehicleCounter(*modelPath, config)
	if err != nil {
		log.Fatalf("Failed to initialize vehicle counter: %v", err)
	}

	// Process video
	if err := counter.processVideo(*inputPath, *outputPath); err != nil {
		log.Fatalf("Failed to process video: %v", err)
	}
}
