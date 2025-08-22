// --- Data Parsing and Processing Functions ---

/**
 * Formats raw Modbus response by removing spaces
 * @param {string} spaceSeparatedHex - Hex string with spaces
 * @returns {string} - Continuous hex string
 */
export function formatRawModbusResponse(spaceSeparatedHex) {
    if (!spaceSeparatedHex || typeof spaceSeparatedHex !== 'string') {
        console.warn("formatRawModbusResponse: Invalid input, returning empty string. Input was:", spaceSeparatedHex);
        return "";
    }
    return spaceSeparatedHex.replace(/\s/g, '');
}

/**
 * Converts hex string to byte array
 * @param {string} hexString - Continuous hex string
 * @returns {Uint8Array} - Byte array
 */
export function hexStringToByteArray(hexString) {
    if (typeof hexString !== 'string' || hexString.length % 2 !== 0) {
        throw new Error(`Invalid hex string for byte array conversion (length: ${hexString.length}). Must be an even number of characters. String: "${hexString}"`);
    }
    const byteArray = new Uint8Array(hexString.length / 2);
    for (let i = 0; i < byteArray.length; i++) {
        byteArray[i] = parseInt(hexString.substr(i * 2, 2), 16);
        if (isNaN(byteArray[i])) {
            throw new Error(`Invalid hex character found in string: "${hexString}" at position ${i*2}`);
        }
    }
    return byteArray;
}

/**
 * Parses sensor data from byte array
 * @param {Uint8Array} byteArray - Raw sensor data bytes
 * @returns {Object} - Parsed sensor values
 */
export function parseSensorData(byteArray) {
    if (!(byteArray instanceof Uint8Array) || byteArray.length < 19) {
        console.warn("parseSensorData: Byte array is too short or invalid. Returning NaNs. Length:", byteArray?.length);
        return { 
            temperature: NaN, 
            humidity: NaN, 
            conductivity: NaN, 
            pH: NaN, 
            nitrogen: NaN, 
            phosphorus: NaN, 
            potassium: NaN, 
            salt: NaN 
        };
    }
    return {
        temperature: ((byteArray[3] << 8) | byteArray[4]) / 10.0,
        humidity: ((byteArray[5] << 8) | byteArray[6]) / 10.0,
        conductivity: (byteArray[7] << 8) | byteArray[8],
        pH: ((byteArray[9] << 8) | byteArray[10]) / 100.0,
        nitrogen: (byteArray[11] << 8) | byteArray[12],
        phosphorus: (byteArray[13] << 8) | byteArray[14],
        potassium: (byteArray[15] << 8) | byteArray[16],
        salt: (byteArray[17] << 8) | byteArray[18]
    };
}