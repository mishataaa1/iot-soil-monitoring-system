// --- API Service for Sensor Data ---
import { CONFIG, AppState } from './config.js';
import { formatRawModbusResponse, hexStringToByteArray, parseSensorData } from './dataParser.js';
import { displaySensorData, showErrorMessage } from './domUtils.js';
import { updateSuggestionsDisplay } from './plantManager.js';

/**
 * Fetches sensor data from API and updates the display
 */
export async function fetchAndDisplaySensorData() {
    const url = `${CONFIG.API_GATEWAY_INVOKE_URL}/devices/${CONFIG.DEVICE_ID_TO_FETCH}`;
    showErrorMessage(''); // Clear any previous error messages
    console.log(`Fetching data from: ${url}`);

    try {
        const response = await fetch(url);
        if (!response.ok) {
            throw new Error(`HTTP error! Status: ${response.status} - ${await response.text()}`);
        }
        
        const awsData = await response.json();
        console.log("Data from AWS API:", awsData);

        // Assuming Lambda returns a FLAT object where awsData.raw_modbus_response exists
        const rawModbusString = awsData.raw_modbus_response; 

        if (rawModbusString === undefined) { 
             console.error("raw_modbus_response is undefined in the awsData object. Check Lambda output and awsData log. awsData:", awsData);
             throw new Error("Critical data (raw_modbus_response) is missing from API response.");
        }

        const continuousHexString = formatRawModbusResponse(rawModbusString);
        const byteArray = hexStringToByteArray(continuousHexString);
        const sensorData = parseSensorData(byteArray);
        
        // Update global state
        AppState.setSensorData(sensorData);

        console.log("Parsed Sensor Values:", sensorData);
        displaySensorData(awsData, sensorData); 
        updateSuggestionsDisplay();

    } catch (error) {
        console.error('Error fetching or processing sensor data:', error);
        showErrorMessage(`Error: ${error.message}. See console.`);
        
        // Reset sensor data on error
        AppState.setSensorData(null);
        
        const defaultErrorValues = { 
            temperature: NaN, 
            humidity: NaN, 
            conductivity: NaN, 
            pH: NaN, 
            nitrogen: NaN, 
            phosphorus: NaN, 
            potassium: NaN, 
            salt: NaN 
        };
        
        displaySensorData( 
            { 
                device_id: CONFIG.DEVICE_ID_TO_FETCH, 
                timestamp: 'Error', 
                raw_modbus_response: 'Error fetching' 
            },
            defaultErrorValues
        );
        updateSuggestionsDisplay();
    }
}