# Integrated IoT Platform for Monitoring Soil Parameters


A complete IoT system that captures 8 soil metrics using ESP32 microcontroller, AWS cloud services, and a responsive web dashboard.


## 🌱 Project Overview

The system collects comprehensive soil data including pH, NPK levels (Nitrogen, Phosphorus, Potassium), moisture, electrical conductivity, salinity, and temperature from a single multi-parameter sensor, transmits data securely to AWS cloud services, and provides real-time monitoring capabilities.

## 🏗️ System Architecture

![System Architecture](docs/architecture.png) 



## 🛠️ Technologies Used

**Hardware & Embedded**
- ESP32 microcontroller
- 8-in-1 soil sensor (pH, NPK, moisture, EC, salinity, temperature)
- MAX485 TTL to RS485 converter module
- Logic level shifter (3.3V ↔ 5V)
- RS485/UART communication protocol
- C++ (Arduino framework)

**Cloud & Backend**
- AWS IoT Core (MQTT broker)
- Amazon DynamoDB (NoSQL database)
- AWS Lambda (serverless functions)
- Amazon API Gateway (REST API)
- AWS IAM (security & permissions)
- CloudFormation (Infrastructure as Code)

**Frontend**
- Vanilla JavaScript (ES6+)
- HTML5 & CSS3

**Security**
- X.509 certificate authentication
- TLS encryption
- AWS IAM policies for least-privilege access

## 📁 Project Structure

```
├── esp32/
│   └── esp-sensor-aws.ino          
├── lambda/
│   └── getSensorDeviceData.mjs    
├── frontend/
│   ├── index.html                 
│   ├── styles.css                
│   └── js/                        
│       ├── apiService.js          
│       ├── config.js              
│       ├── dataParser.js         
│       ├── domUtils.js           
│       ├── main.js              
│       ├── plantManager.js        
│       └── plantProfiles.js       
├── infrastructure/
│   └── cloudformation.yaml         
├── docs/
│   ├── architecture.png           
│   ├── sensor_datasheet.pdf       
│   ├── wiring.png                 
│   └── web_dashboard.png        
└── README.md
```



##  Note for Reviewers

This is a project requiring:
- Physical hardware setup
- AWS account with proper permissions
- Device certificates and private keys

