## Project Milestones

The Smart Study Station is developed in two milestones, progressing from a basic hardware-controlled study timer to a fully integrated system with environmental monitoring and web-based data access.

### Milestone 1 – Basic System (Core Logic and GPIO)

The first milestone focuses on implementing the core study timer functionality and establishing communication between the BeagleY-AI and external hardware components.

**Key Objectives:**
- Configure Linux and the C/C++ development environment on the BeagleY-AI.
- Implement GPIO interfaces for the rotary encoder and physical push buttons.
- Configure GPIO outputs to control status LEDs and the buzzer.
- Develop timer logic to manage study, break, paused, and idle states.
- Connect physical inputs to timer operations and provide visual and audio feedback.

**Deliverable:** A functional study timer that accepts physical inputs and provides LED and audio feedback without requiring a display.

### Milestone 2 – Environment Monitoring and Integration (I2C and Web)

The second milestone expands the basic study timer by introducing environmental monitoring, an LCD interface, local data storage, and web-based access to session information.

**Key Objectives:**
- Interface an LCD screen through I2C to display timer information, operating modes, and sensor data.
- Integrate an ambient-light sensor and sound-level sensor to monitor the study environment.
- Implement file I/O operations in C/C++ to store session history and environmental readings locally on the SD card.
- Develop a lightweight local web server to access stored logs.
- Display session history and environmental data through a web interface over Ethernet or Wi-Fi.

**Deliverable:** A fully integrated Smart Study Station featuring environmental monitoring, an LCD user interface, local data logging, and web-based access to recorded session information.
