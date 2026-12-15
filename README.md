# ECE 528/L - Robotics and Embedded Systems with Lab
**CSU Northridge**

**Department of Electrical and Computer Engineering**

## Object Detection Final Project
This final project introduces an Object Detection algorithm with an emphasis on learning about Analog-to-Digital Conversion (ADC). We will demonstrate this final project on the LaunchPad, which serves as the brain for analog peripheral devices, such as the Sharp GP2Y0A21YK0F Analog Distance Sensors.

This project interfaces the analog sensors with the Precision ADC module, where the 14-bit analog-to-digital converter module uses the ADC14 registers.

The Sharp GP2Y0A21YK0F Analog Distance Sensors is a distance measuring sensor unit, which outputs a voltage value that the Precision ADC module uses to convert into 14-bit data. The analog sensors have a detection range of 10-80cm, and contains an operation voltage between 4.5-5.5V.

By the completion of this project, we were able to:
* Configure the Precision ADC module, in order to convert analog signals to 14-bit data values.

* Utilize the conversion formulas located in the ADC-14 Core, located in the Precision ADC Module.

* Configure the 3 Sharp GP2Y0A21YK0F Analog Distance Sensors that are located on the MSP432 LaunchPad Chassis

* Verify the correctness of the code, by using terminal outputs and environmental testing for efficient and correct output results.

### Block Diagram
This is the algorithmic block diagram for the autonomous object detection 
robot

![block diagram](images/block_diagram.png)

### Pinout
| Component Signal | MSP432 LaunchPad Pin |
| ----------- | ----------- |
|Left IR sensor VOUT (A16) | P9.1 |
|Center IR sensor VOUT (A14) | P6.1 |
|Right IR sensor VOUT (A17) | P9.0 |
|All three IR sensors VCC | 5V |
|All three IR sensors GND | GND |

### Components Used
| Description | Quantity | Manufacturer |
| ----------- | -------- | ------------ |
| MSP432 Launch Pad | 1 | Texas Instruments |
| USB-A to Micro-USB Cable | 1 | N/A |
| TI-RSLK MAX Chassis  | 1 | Pololu |
| Sharp GP2Y0A21YK0F Analog Distance Sensors | 3 | Pololu |

### Analysis and Results
This is the terminal outputs that demonstrates the raw ADC outputs, given the left, center, and right sensors (LHS) & the ADC outputs after conversion demonstrated in mm (RHS)
![sensor terminal 1](images/terminal_output_1.png)
![sensor terminal 2](images/terminal_output_2.png)

This is the video demonstrating that the code works with the MSP432 LaunchPad and Analog Sensors:
https://www.youtube.com/shorts/wQ1hSP6J590

### Known Issues and Limitations 
 - The algorithm output's range saturates at a certain value, 800 mm. This is due to the Sharp analog sensors. which ranges from 10-80 cm. This is a limitation because anything outside of the range isn't registered and labeled as 800 mm in the terminal.

 ### Author Contribution
| Lab Report Contributions| Group Member | Implementation Contributions | Group Member |
| ---- | ------------ | ------- | ------- |
|Overview | Feranmi | Source Code | Brendan & Feranmi |
| Components Used | N/A | Robot Demonstration | Feranmi |
| Analysis and Results | Feranmi | Terminal Outputs | Feranmi |
| Known Issues and Limitations | Brendan | References | Feranmi |
| Author Contribution | Feranmi | System Architecture | Brendan 

### References
[1] Texas Instruments, MSP432P401R SimpleLink Microcontroller LaunchPad Development Kit (MSP-EXP432P401R) User’s Guide, SLAU597F, rev. F, Mar. 2018. Accessed: Oct. 9, 2026. [Online]. Available: LaunchPad user’s guide.

[2] Texas Instruments, Texas Instruments Robotics System Learning Kit User Guide, SEKP166, 2019. Accessed: Oct. 9, 2026. [Online]. Available: TI-RSLK MAX user guide.

[3] Pololu Corporation, "Distance Measuring Sensor Unit
Measuring distance: 10 to 80 cm Analog output type" schematic diagram, Accessed: Dec. 14. 2026. [Online]. Available: GP2Y0A21YK0F schematic.

[4] Texas Instruments, Code Composer Studio User’s Guide, ver. 20.2.0. Accessed: Oct. 9, 2026. [Online]. Available: Code Composer Studio documentation.

[5] Microsoft, “Documentation for Visual Studio Code.” Accessed: Oct. 9, 2026. [Online]. Available: Visual Studio Code documentation.

[6] Keysight Technologies, Keysight InfiniiVision 1200 X-Series and EDUX1052A/G Oscilloscopes User’s Guide, 3rd ed., manual no. N2137-97015, Jan. 2020. Accessed: Oct. 9, 2026. [Online]. Available: Oscilloscope user’s guide.

[7] Texas Instruments, “Debounce a switch,” application brief SCEA094, Oct. 2020. Accessed: Oct. 9, 2026. [Online]. Available: Debounce a switch.

* Pololu Gearmotor with Encoder - [Product Link](https://www.pololu.com/product/3675)
* Three Sharp GP2Y0A21YK0F Analog Distance Sensors (10 - 80 cm) - [Product Link](https://www.pololu.com/product/136)