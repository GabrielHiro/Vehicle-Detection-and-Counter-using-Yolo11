#pragma once

#include <vector>

/**
 * @brief Hungarian Algorithm implementation for assignment problems
 * 
 * This class solves the assignment problem using the Hungarian algorithm,
 * which is essential for matching detections to tracks in the SORT algorithm.
 */
class HungarianAlgorithm {
public:
    /**
     * @brief Solve assignment problem using Hungarian algorithm
     * @param cost_matrix 2D cost matrix where cost_matrix[i][j] is the cost 
     *                    of assigning item i to job j
     * @param assignments Output vector of assignments where assignments[i] 
     *                    contains the job assigned to item i (-1 if unassigned)
     * @return Total cost of the optimal assignment
     */
    static double solve(const std::vector<std::vector<double>>& cost_matrix,
                        std::vector<int>& assignments);

private:
    /**
     * @brief Find minimum element in each row and subtract from all elements in that row
     * @param matrix Input matrix to modify
     */
    static void subtractRowMinima(std::vector<std::vector<double>>& matrix);

    /**
     * @brief Find minimum element in each column and subtract from all elements in that column
     * @param matrix Input matrix to modify
     */
    static void subtractColumnMinima(std::vector<std::vector<double>>& matrix);

    /**
     * @brief Cover all zeros with minimum number of lines
     * @param matrix Input matrix
     * @param row_cover Output row cover array
     * @param col_cover Output column cover array
     * @return Number of covering lines
     */
    static int coverZeros(const std::vector<std::vector<double>>& matrix,
                          std::vector<bool>& row_cover,
                          std::vector<bool>& col_cover);

    /**
     * @brief Find uncovered minimum and adjust matrix
     * @param matrix Matrix to adjust
     * @param row_cover Row cover array
     * @param col_cover Column cover array
     */
    static void adjustMatrix(std::vector<std::vector<double>>& matrix,
                             const std::vector<bool>& row_cover,
                             const std::vector<bool>& col_cover);

    /**
     * @brief Find optimal assignment from covered zeros
     * @param matrix Input matrix
     * @param assignments Output assignments
     * @return true if assignment found, false otherwise
     */
    static bool findAssignment(const std::vector<std::vector<double>>& matrix,
                               std::vector<int>& assignments);
};