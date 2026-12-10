# Task 1 – Memory and Execution Time Analysis

## 1. Memory Analysis

The Battery Management System uses arrays and variables to store battery information.

- Number of battery cells: 16
- Data type used for cell voltage: float
- Memory required for 16 cell voltage values: 16 × 4 = 64 bytes
- Seven additional float variables: 7 × 4 = 28 bytes
- Two integer variables: 2 × 4 = 8 bytes
- One Boolean variable: 1 byte

**Basic field memory estimate: 101 bytes**

Note: This is an estimate of the listed data fields only. Actual memory usage may be higher due to structure padding, the String object, and other program variables.

## 2. Scalability

The number of cells is controlled using the `NUM_CELLS` constant.

The same battery analysis algorithm can support different cell counts by changing this constant and providing the required measurement inputs.

For 4 cells, the voltage array stores 4 readings. For 16 cells, it stores 16 readings.

## 3. Execution Time Analysis

The battery analysis algorithm checks each cell voltage to identify the weakest and strongest cells and calculate voltage imbalance and average SoC.

- Algorithm complexity: O(N)
- N represents the number of battery cells.
- Sampling interval: 500 milliseconds.
- Execution time is measured using `micros()` before and after `analyzeBattery()`.

The actual execution time should be recorded from the Serial Monitor output.

## 4. Conclusion

The modular design supports scaling from 4 to 16 cells by changing the cell-count configuration and measurement inputs. Memory requirements and processing work increase approximately linearly with the number of cells.
