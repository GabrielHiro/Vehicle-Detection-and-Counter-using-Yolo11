#include "HungarianAlgorithm.h"
#include <limits>
#include <algorithm>

double HungarianAlgorithm::solve(const std::vector<std::vector<double>>& cost_matrix,
                                 std::vector<int>& assignments) {
    if (cost_matrix.empty() || cost_matrix[0].empty()) {
        assignments.clear();
        return 0.0;
    }

    int n_rows = cost_matrix.size();
    int n_cols = cost_matrix[0].size();
    int n = std::max(n_rows, n_cols);

    // Create square matrix
    std::vector<std::vector<double>> matrix(n, std::vector<double>(n, 0.0));
    
    // Copy original matrix
    for (int i = 0; i < n_rows; ++i) {
        for (int j = 0; j < n_cols; ++j) {
            matrix[i][j] = cost_matrix[i][j];
        }
    }
    
    // Fill additional rows/columns with large values
    double max_cost = 0.0;
    for (int i = 0; i < n_rows; ++i) {
        for (int j = 0; j < n_cols; ++j) {
            max_cost = std::max(max_cost, cost_matrix[i][j]);
        }
    }
    max_cost += 1.0;
    
    for (int i = n_rows; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            matrix[i][j] = max_cost;
        }
    }
    for (int i = 0; i < n; ++i) {
        for (int j = n_cols; j < n; ++j) {
            matrix[i][j] = max_cost;
        }
    }

    // Step 1: Subtract row minima
    subtractRowMinima(matrix);
    
    // Step 2: Subtract column minima
    subtractColumnMinima(matrix);
    
    std::vector<bool> row_cover(n, false);
    std::vector<bool> col_cover(n, false);
    
    // Main algorithm loop
    while (true) {
        // Step 3: Cover all zeros with minimum number of lines
        std::fill(row_cover.begin(), row_cover.end(), false);
        std::fill(col_cover.begin(), col_cover.end(), false);
        
        int num_lines = coverZeros(matrix, row_cover, col_cover);
        
        if (num_lines >= n) {
            // Optimal assignment found
            break;
        }
        
        // Step 4: Create additional zeros
        adjustMatrix(matrix, row_cover, col_cover);
    }
    
    // Extract assignment
    assignments.resize(n_rows, -1);
    if (!findAssignment(matrix, assignments)) {
        // Fallback: greedy assignment
        for (int i = 0; i < n_rows; ++i) {
            int best_j = -1;
            double best_cost = std::numeric_limits<double>::max();
            for (int j = 0; j < n_cols; ++j) {
                if (cost_matrix[i][j] < best_cost) {
                    best_cost = cost_matrix[i][j];
                    best_j = j;
                }
            }
            assignments[i] = best_j;
        }
    }
    
    // Calculate total cost
    double total_cost = 0.0;
    for (int i = 0; i < n_rows; ++i) {
        if (assignments[i] >= 0 && assignments[i] < n_cols) {
            total_cost += cost_matrix[i][assignments[i]];
        }
    }
    
    return total_cost;
}

void HungarianAlgorithm::subtractRowMinima(std::vector<std::vector<double>>& matrix) {
    int n = matrix.size();
    
    for (int i = 0; i < n; ++i) {
        double min_val = *std::min_element(matrix[i].begin(), matrix[i].end());
        for (int j = 0; j < n; ++j) {
            matrix[i][j] -= min_val;
        }
    }
}

void HungarianAlgorithm::subtractColumnMinima(std::vector<std::vector<double>>& matrix) {
    int n = matrix.size();
    
    for (int j = 0; j < n; ++j) {
        double min_val = std::numeric_limits<double>::max();
        for (int i = 0; i < n; ++i) {
            min_val = std::min(min_val, matrix[i][j]);
        }
        for (int i = 0; i < n; ++i) {
            matrix[i][j] -= min_val;
        }
    }
}

int HungarianAlgorithm::coverZeros(const std::vector<std::vector<double>>& matrix,
                                   std::vector<bool>& row_cover,
                                   std::vector<bool>& col_cover) {
    int n = matrix.size();
    
    // Find zeros and mark rows/columns
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (matrix[i][j] == 0.0 && !row_cover[i] && !col_cover[j]) {
                row_cover[i] = true;
                col_cover[j] = true;
            }
        }
    }
    
    // Count covering lines
    int num_lines = 0;
    for (int i = 0; i < n; ++i) {
        if (row_cover[i]) num_lines++;
        if (col_cover[i]) num_lines++;
    }
    
    return num_lines;
}

void HungarianAlgorithm::adjustMatrix(std::vector<std::vector<double>>& matrix,
                                      const std::vector<bool>& row_cover,
                                      const std::vector<bool>& col_cover) {
    int n = matrix.size();
    
    // Find minimum uncovered value
    double min_uncovered = std::numeric_limits<double>::max();
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (!row_cover[i] && !col_cover[j]) {
                min_uncovered = std::min(min_uncovered, matrix[i][j]);
            }
        }
    }
    
    // Adjust matrix
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (row_cover[i] && col_cover[j]) {
                // Covered twice: add minimum
                matrix[i][j] += min_uncovered;
            } else if (!row_cover[i] && !col_cover[j]) {
                // Uncovered: subtract minimum
                matrix[i][j] -= min_uncovered;
            }
            // Covered once: no change
        }
    }
}

bool HungarianAlgorithm::findAssignment(const std::vector<std::vector<double>>& matrix,
                                        std::vector<int>& assignments) {
    int n = matrix.size();
    int n_rows = assignments.size();
    
    std::vector<bool> col_assigned(n, false);
    
    for (int i = 0; i < n_rows; ++i) {
        assignments[i] = -1;
        
        // Find an unassigned zero in this row
        for (int j = 0; j < n; ++j) {
            if (matrix[i][j] == 0.0 && !col_assigned[j]) {
                assignments[i] = j;
                col_assigned[j] = true;
                break;
            }
        }
    }
    
    // Check if assignment is complete
    for (int i = 0; i < n_rows; ++i) {
        if (assignments[i] == -1) {
            return false;
        }
    }
    
    return true;
}