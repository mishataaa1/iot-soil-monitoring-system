// --- DOM Utility Functions ---

/**
 * Updates text content of an element by ID
 * @param {string} elementId - ID of the element to update
 * @param {*} text - Text content to set
 */
export function updateTextContent(elementId, text) {
    const element = document.getElementById(elementId);
    if (element) {
        element.textContent = (text === undefined || text === null || (typeof text === 'number' && isNaN(text))) ? 'N/A' : text;
    } else {
        // console.warn(`Element with ID '${elementId}' not found.`); // Optional warning
    }
}

/**
 * Displays sensor data in the DOM
 * @param {Object} apiData - Raw data from API
 * @param {Object} parsedValues - Parsed sensor values
 */
export function displaySensorData(apiData, parsedValues) {
    updateTextContent('device_id_val', apiData.device_id);
    updateTextContent('timestamp_val', apiData.timestamp ? new Date(apiData.timestamp).toLocaleString() : 'N/A');
    updateTextContent('raw_modbus_from_aws', apiData.raw_modbus_response);

    const sensorDisplayConfig = [
        { key: 'temperature', id: 'temperature_val', fixed: 1 }, 
        { key: 'humidity', id: 'humidity_val', fixed: 1 },
        { key: 'conductivity', id: 'conductivity_val' }, 
        { key: 'pH', id: 'pH_val', fixed: 2 },
        { key: 'nitrogen', id: 'nitrogen_val' }, 
        { key: 'phosphorus', id: 'phosphorus_val' },
        { key: 'potassium', id: 'potassium_val' }, 
        { key: 'salt', id: 'salt_val' }
    ];

    for (const sensor of sensorDisplayConfig) {
        let value = parsedValues[sensor.key];
        if (typeof value === 'number' && !isNaN(value) && sensor.fixed !== undefined) {
            value = value.toFixed(sensor.fixed);
        }
        updateTextContent(sensor.id, value);
    }
}

/**
 * Shows or hides error message
 * @param {string} message - Error message to display (empty string to hide)
 */
export function showErrorMessage(message) {
    const errorElement = document.getElementById('error-message');
    if (errorElement) {
        errorElement.textContent = message;
    }
}