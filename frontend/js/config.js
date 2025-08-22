// --- Configuration Constants ---
export const CONFIG = {
    API_GATEWAY_INVOKE_URL: 'your_api_url',
    DEVICE_ID_TO_FETCH: 'esp-sensor-01'
};

// --- Global State ---
export const AppState = {
    currentPlantProfile: null,
    currentSensorData: null,
    
    setPlantProfile(profile) {
        this.currentPlantProfile = profile;
    },
    
    setSensorData(data) {
        this.currentSensorData = data;
    }
};