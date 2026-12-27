# ESP32 Appliance Identification and Energy Monitoring System

## 1. Introduction

For my final-year project in Computer Engineering at the Cape Peninsula University of Technology, I designed and developed a non-intrusive appliance identification and energy monitoring system using an ESP32 microcontroller.

The idea behind this project was to develop a system that would allow users to identify which electrical appliances are operating and monitor their energy consumption from a single point of measurement. This would eliminate the need to install individual monitoring devices on every electrical appliance.

The project incorporates embedded systems, digital signal processing and machine learning concepts to extract and analyse the electrical characteristics of different appliances.

## 2. Problem Statement

One of the challenges associated with conventional electricity monitoring systems is that they provide users with the overall energy consumption of a household without specifying how much energy is being consumed by each individual appliance.

This makes it difficult for users to determine which appliances contribute the most towards their electricity consumption and identify where electricity can be saved.

To address this problem, I developed a system that aims to identify individual electrical appliances based on their unique electrical characteristics while making use of a single point of measurement.

## 3. Project Objectives

The main objective of this project was to design and implement a non-intrusive appliance identification and energy monitoring system using an ESP32 microcontroller.

The specific objectives were to:

- Measure electrical signals from a single point of measurement.
- Extract electrical characteristics associated with different appliances using digital signal processing.
- Develop a system capable of learning and identifying different electrical appliances.
- Monitor the energy consumption of individual appliances.
- Develop a web-based dashboard to display the measured electrical parameters and identified appliances in real time.
- Evaluate the system's ability to distinguish between different electrical appliances under varying operating conditions.
- Develop a cost-effective alternative to installing individual monitoring devices on each appliance.

## 4. System Architecture

The system was divided into four main stages, namely data acquisition, signal processing, appliance identification and data visualisation.

### 4.1 Data Acquisition

The data acquisition stage was responsible for obtaining electrical signals using sensors connected to the ESP32 microcontroller. The measured signals were sampled and processed to obtain the electrical characteristics required for appliance identification.

### 4.2 Digital Signal Processing

The sampled electrical signals were processed to extract features that could be used to differentiate between electrical appliances. The purpose of this stage was to obtain meaningful information from the measured signals while reducing the influence of unwanted noise.

### 4.3 Appliance Identification

The extracted features were used to develop a model capable of learning the electrical characteristics of different appliances. Once the system had learnt these characteristics, it could compare newly measured signals against previously recorded appliance signatures to determine which appliance was operating.

### 4.4 Data Visualisation

A web-based dashboard was developed to allow users to interact with the system and view the appliance identification results. The dashboard also provided an interface for recording appliance signatures and monitoring the system's operation.

## 5. Hardware Components

The selection of hardware components was based on the processing requirements of the system, availability of components, cost and the ability to perform real-time signal processing.

| Component | Function |
|---|---|
| ESP32-WROOM | Data acquisition, signal processing, appliance identification and wireless communication |
| Current sensor | Measures the current drawn by electrical appliances |
| OLED display | Displays system information and operating status |
| Signal conditioning circuit | Conditions the measured electrical signals for the ESP32 analogue inputs |
| Power supply | Supplies the required operating voltage to the system |

### 5.1 ESP32 Microcontroller

The ESP32 was selected as the main processing unit of the system due to its dual-core processor, built-in Wi-Fi capabilities and analogue-to-digital converters.

The advantage of using the ESP32 was that it allowed me to perform data acquisition, signal processing and appliance identification on a single microcontroller while also providing wireless communication between the system and the user interface.

### 5.2 Current Sensor

A non-intrusive current sensor was used to obtain the current waveform associated with the operation of different electrical appliances.

The purpose of using a non-intrusive current sensor was to allow current measurements to be taken without having to modify the internal circuitry of individual appliances.

### 5.3 OLED Display

An OLED display was incorporated into the system to provide the user with information regarding the operation of the system without having to access the web-based dashboard.

## 6. Software Implementation

The software implementation was divided into different modules to simplify the development, testing and troubleshooting of the system.

The firmware was developed using C++ within the Arduino IDE, while the web-based dashboard was developed using HTML, CSS and JavaScript.

### 6.1 Signal Sampling

The ESP32 was configured to sample the electrical signals at a sampling frequency of 12.8 kHz per channel. A total of 2,048 samples were collected per sampling window, resulting in a sampling duration of 160 ms.

The collected samples were then processed to extract the electrical characteristics associated with the appliance being monitored.

### 6.2 Feature Extraction

A Fast Fourier Transform (FFT) was implemented to convert the sampled current signal from the time domain into the frequency domain.

The following features were extracted for appliance identification.

- Root Mean Square (RMS) signal magnitude
- Crest factor
- Fundamental frequency component
- Third harmonic
- Fifth harmonic
- Seventh harmonic
- Ninth harmonic

These features were used to obtain an electrical signature associated with each appliance.

### 6.3 Appliance Learning and Identification

The system was developed to allow the user to record and label the electrical signatures of different appliances.

Once an appliance had been recorded, its electrical characteristics were stored and used as a reference for future identification.

I also incorporated an unknown appliance detection mechanism to prevent the system from incorrectly identifying an appliance when its measured characteristics did not sufficiently match those of previously recorded appliances.

### 6.4 Web-Based Dashboard

The web-based dashboard was developed to provide an interface through which the user could interact with the system.

The dashboard allows the user to:

- Record new appliances.
- Monitor incoming sensor readings.
- View appliance identification results.
- View the similarity between measured and stored electrical signatures.
- Monitor the operating status of the system.

## 7. Working Principle

The working principle of the system is based on the fact that different electrical appliances exhibit different electrical characteristics during operation.

For example, an electrical heater is predominantly a resistive load, whereas a fan incorporates an electric motor, which introduces inductive characteristics. These differences can be observed by analysing their respective current waveforms.

I made use of these differences to develop a system capable of learning and identifying electrical appliances based on their electrical signatures.

The operation of the system follows the sequence below.

1. Establish a baseline measurement to determine the existing noise level.
2. Switch on the electrical appliance.
3. Acquire the current signal using the current sensor.
4. Process the acquired signal using the ESP32.
5. Extract the electrical characteristics of the appliance.
6. Compare the extracted characteristics against previously recorded appliance signatures.
7. Identify the appliance and display the results on the web-based dashboard.

## 8. Mathematical Equations

The following mathematical equations were used in the development of the signal processing and appliance identification algorithms.

### 8.1 Root Mean Square (RMS)

The RMS value was calculated to determine the effective magnitude of the sampled current signal.

$$
I_{RMS}=\sqrt{\frac{1}{N}\sum_{n=0}^{N-1}i[n]^2}
$$

Where:

- $I_{RMS}$ = RMS current signal magnitude
- $i[n]$ = Individual current signal sample after offset removal
- $N$ = Total number of samples

In the uncalibrated prototype, the RMS magnitude is expressed in ADC counts.

### 8.2 Crest Factor

The crest factor was calculated to determine the relationship between the peak value and the RMS value of the current waveform.

$$
CF=\frac{I_{peak}}{I_{RMS}}
$$

The crest factor assists in differentiating between appliances that draw similar RMS current but exhibit different waveform characteristics.

### 8.3 Fast Fourier Transform (FFT)

The FFT was used to analyse the frequency components present in the acquired current signal.

The Discrete Fourier Transform is represented by the following equation.

$$
X[k]=\sum_{n=0}^{N-1}x[n]e^{-j2\pi kn/N}
$$

A Hann window was applied to the sampled signal before performing the FFT to reduce spectral leakage.

### 8.4 Sampling Window

The sampling window was calculated using the following equation.

$$
T=\frac{N}{f_s}
$$

Substituting the values used in the system:

$$
T=\frac{2048}{12800}
$$

$$
\boxed{T=160\text{ ms}}
$$

At a nominal supply frequency of 50 Hz, this represents eight complete electrical cycles.

### 8.5 Harmonic Ratios

The harmonic components were expressed relative to the fundamental frequency component.

$$
H_n=\frac{I_n}{I_1}
$$

| Harmonic | Frequency |
|---|---:|
| Fundamental | 50 Hz |
| Third harmonic | 150 Hz |
| Fifth harmonic | 250 Hz |
| Seventh harmonic | 350 Hz |
| Ninth harmonic | 450 Hz |

These harmonic ratios were used as additional features to differentiate between electrical appliances.

## 9. Appliance Identification Algorithm

For the appliance identification stage, I implemented a K-Nearest Neighbours algorithm using three nearest neighbours.

The reason for using this approach was that it allowed the system to learn new appliance signatures directly on the ESP32 without requiring the model to be retrained on an external computer.

### 9.1 Training Process

Before an appliance could be identified, the system had to learn its electrical characteristics.

The system was configured to collect 24 valid feature samples during each training session. These samples were stored together with their respective appliance labels in the non-volatile memory of the ESP32.

The prototype was configured to accommodate the following appliances.

- Electric iron
- Electric heater
- Electric fan

### 9.2 Distance Calculation

A scaled Euclidean distance calculation was used to determine the similarity between the newly acquired electrical signature and the previously recorded appliance signatures.

$$
d=\sqrt{\frac{1}{m}\sum_{j=1}^{m}
\left(\frac{x_j-y_j}{s_j}\right)^2}
$$

Where:

- $d$ = Calculated distance
- $x_j$ = Newly acquired feature
- $y_j$ = Previously stored feature
- $s_j$ = Scaling factor
- $m$ = Number of feature positions

A smaller distance indicates a greater similarity between the two electrical signatures.

### 9.3 Classification Process

The algorithm selects the three closest stored electrical signatures and applies a majority voting process to determine the identity of the appliance.

At least two qualifying neighbours must correspond to the same appliance before a classification can be accepted.

### 9.4 Unknown Appliance Detection

One of the challenges I had to address was the possibility of the system identifying an appliance that it had never been trained to recognise.

To address this, I implemented distance thresholds and an ambiguity detection mechanism. If the measured electrical signature does not sufficiently match the stored appliance signatures, the system returns an unknown or ambiguous classification.

This prevents the system from automatically assigning every measured signal to a previously recorded appliance.

## 10. System Implementation

After developing the individual modules, I integrated them to form a complete system capable of acquiring electrical signals, processing the acquired data, learning appliance signatures and displaying the identification results.

The ESP32 was configured to operate as a Wi-Fi access point, allowing users to connect directly to the system using a smartphone or computer without requiring an external internet connection.

A web server was implemented on the ESP32 to host the dashboard and facilitate communication between the user interface and the microcontroller.

## 11. Project Folder Structure

I divided the project into different folders to separate the firmware, user interface and testing components.

| File or folder | Description |
|---|---|
| `firmware/` | Contains the ESP32 firmware |
| `EnergyMonitor.ino` | Main program responsible for integrating the system |
| `config.h` | Contains system configuration parameters |
| `energy_dsp.h` | Digital signal processing and FFT implementation |
| `current_signature.h` | Electrical feature extraction |
| `online_model.h` | Appliance classification algorithm |
| `real_learning.h` | Appliance training and storage |
| `raw_policy.h` | Baseline measurement and signal validation |
| `oled.h` | OLED display functionality |
| `web_ui.h` | Embedded web-based user interface |
| `dashboard/` | Contains the standalone dashboard interface |
| `tests/` | Contains the automated software tests |

## 12. Installation and Configuration

### 12.1 Software Requirements

- Arduino IDE
- ESP32 board support package
- Python 3
- Node.js
- C++17 compiler
- Web browser

### 12.2 Firmware Installation

1. Download the project repository.
2. Open the `EnergyMonitor.ino` file using the Arduino IDE.
3. Install the ESP32 board support package.
4. Select the ESP32 Dev Module board.
5. Configure the Wi-Fi access point password in `config.h` locally.
6. Select the appropriate communication port.
7. Verify and upload the firmware to the ESP32.
8. Connect to the Wi-Fi network created by the ESP32.
9. Access the dashboard using a web browser.

## 13. Testing and Results

The purpose of testing was to determine whether the individual software modules performed their intended functions and whether the system could distinguish between different electrical signatures.

The software was tested using simulated electrical signals and automated test routines.

### 13.1 Signal Processing and Classification Tests

| Test performed | Result |
|---|---|
| Baseline measurement | Passed |
| Single appliance recognition | Passed |
| Recognition of three trained appliance classes | Passed |
| Recognition of variations in trained signatures | Passed |
| Unknown appliance rejection | Passed |
| Excessive noise rejection | Passed |
| Signal clipping detection | Passed |
| Missing sample detection | Passed |
| Training data storage and restoration logic | Passed |

### 13.2 Dashboard Functionality Tests

| Test performed | Result |
|---|---|
| Raw data recording | Passed |
| Appliance learning interface | Passed |
| Similarity indication | Passed |
| Invalid measurement rejection | Passed |
| Outdated measurement detection | Passed |
| Unconfirmed identification suppression | Passed |

### 13.3 Discussion of Results

The results obtained from the automated software tests indicated that the implemented algorithm was capable of learning and differentiating between the simulated electrical signatures used during testing.

The system was also capable of rejecting unknown electrical signatures and preventing invalid measurements from being used during the learning process.

One of the important aspects of this project was ensuring that the system could determine when an appliance could not be identified with sufficient confidence.

Further physical testing is required to determine the classification accuracy of the system under actual operating conditions.

## 14. System Limitations

During the development of the system, I identified the following limitations.

- Electrical appliances with similar characteristics may be difficult to differentiate.
- The processing and memory capabilities of the ESP32 limit the complexity of the machine learning model.
- Electrical noise may affect the quality of the acquired signals.
- The current implementation requires calibration before accurate physical energy consumption measurements can be obtained.
- The identification of multiple appliances operating simultaneously requires further development.
- The current physical learning implementation accommodates three predefined appliance classes.

## 15. Future Improvements

Should I continue with the development of this project, I would focus on the following improvements.

- Increasing the number of appliances that the system can identify.
- Implementing simultaneous appliance identification.
- Improving the accuracy of the classification algorithm.
- Implementing calibrated energy consumption measurements.
- Incorporating electricity tariff calculations in South African Rand.
- Developing a mobile application for remote monitoring.
- Implementing historical energy consumption analysis.
- Designing a dedicated printed circuit board (PCB).

## 16. Conclusion

The development of this project allowed me to integrate the knowledge and skills I acquired throughout my Computer Engineering studies into a single engineering application.

Through this project, I gained practical experience in embedded systems, digital signal processing, machine learning, wireless communication and software development.

The project also allowed me to understand the challenges associated with implementing machine learning algorithms on microcontrollers with limited computational resources.

Although further development and physical validation are required, the project demonstrated the feasibility of using electrical signatures and embedded signal processing for appliance identification under simulated test conditions.
