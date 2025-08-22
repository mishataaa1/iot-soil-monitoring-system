// --- Main Application Entry Point ---
import { renderPlantSelector } from './plantManager.js';
import { fetchAndDisplaySensorData } from './apiService.js';

/**
 * Initialize the application
 */
function initializeApp() {
    renderPlantSelector();
    fetchAndDisplaySensorData(); // Initial fetch
    
    // Set up refresh button event listener
    const refreshButton = document.getElementById('refresh-data-button');
    if (refreshButton) {
        refreshButton.addEventListener('click', fetchAndDisplaySensorData);
    }
}

// --- Application Initialization ---
document.addEventListener('DOMContentLoaded', initializeApp);