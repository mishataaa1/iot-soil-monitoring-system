// --- Plant Profile Management ---
import { plantProfiles } from './plantProfiles.js';
import { AppState } from './config.js';

/**
 * Renders plant selector buttons in the DOM
 */
export function renderPlantSelector() {
    const selectorDiv = document.getElementById('plant-selector');
    if (!selectorDiv) {
        console.error("Plant selector div not found!");
        return;
    }
    selectorDiv.innerHTML = ''; 

    for (const plantKey in plantProfiles) {
        const plant = plantProfiles[plantKey];
        const button = document.createElement('button');
        button.textContent = plant.displayName;
        button.onclick = () => selectPlant(plantKey);
        selectorDiv.appendChild(button);
    }
}

/**
 * Selects a plant profile and updates UI
 * @param {string} plantKey - Key of the plant profile to select
 */
export function selectPlant(plantKey) {
    if (!plantProfiles[plantKey]) {
        console.error(`Plant profile for key "${plantKey}" not found.`);
        return;
    }
    
    AppState.setPlantProfile(plantProfiles[plantKey]);
    
    const selectedPlantNameEl = document.getElementById('selected-plant-name');
    if (selectedPlantNameEl) {
        selectedPlantNameEl.textContent = AppState.currentPlantProfile.displayName;
    }
    
    // Update button states
    const buttons = document.querySelectorAll('#plant-selector button');
    buttons.forEach(btn => {
        if (btn.textContent.includes(plantProfiles[plantKey].displayName.split(" ")[0])) { 
            btn.classList.add('active');
        } else {
            btn.classList.remove('active');
        }
    });
    
    updateSuggestionsDisplay();
    console.log("Selected plant:", AppState.currentPlantProfile.displayName);
}

/**
 * Generates care suggestions based on current sensor values and plant profile
 * @param {Object} currentValues - Current sensor readings
 * @param {Object} plantProfile - Selected plant profile
 * @returns {Array} Array of suggestion objects
 */
export function generateSuggestions(currentValues, plantProfile) {
    const suggestions = [];
    if (!plantProfile) return [{ text: "Please select a plant profile first.", type: "no-suggestions" }];
    if (!currentValues) return [{ text: "Sensor data is not yet available.", type: "no-suggestions" }];

    function checkParam(paramKey, displayName) {
        const profileParam = plantProfile[paramKey];
        const currentValue = currentValues[paramKey];

        if (profileParam && typeof profileParam.min === 'number' && typeof profileParam.max === 'number' &&
            typeof currentValue === 'number' && !isNaN(currentValue)) {
            let suggestionText = `${displayName} (${currentValue.toFixed(1)}${profileParam.unit || ''}) `;
            let suggestionType = 'optimal';

            if (currentValue < profileParam.min) {
                suggestionText += `is low. Ideal: ${profileParam.min}-${profileParam.max}${profileParam.unit || ''}. ${profileParam.suggestionLow || "Consider increasing."}`;
                suggestionType = 'warning-low';
            } else if (currentValue > profileParam.max) {
                suggestionText += `is high. Ideal: ${profileParam.min}-${profileParam.max}${profileParam.unit || ''}. ${profileParam.suggestionHigh || "Consider decreasing."}`;
                suggestionType = 'warning-high';
            } else {
                suggestionText += `is optimal (Range: ${profileParam.min}-${profileParam.max}${profileParam.unit || ''}).`;
            }
            suggestions.push({ text: suggestionText, type: suggestionType });
        }
    }

    checkParam('temperature', 'Temperature');
    checkParam('humidity', 'Humidity');
    checkParam('pH', 'pH');
    checkParam('nitrogen', 'Nitrogen');
    checkParam('phosphorus', 'Phosphorus');
    checkParam('potassium', 'Potassium');
    checkParam('conductivity', 'Conductivity (EC)');

    if (suggestions.length === 0 && plantProfile) {
        suggestions.push({ 
            text: `All checked parameters for ${plantProfile.displayName} are within optimal ranges or data is unavailable for comparison.`, 
            type: 'optimal' 
        });
    }
    return suggestions;
}

/**
 * Displays suggestions in the DOM
 * @param {Array} suggestionsArray - Array of suggestion objects
 */
export function displaySuggestions(suggestionsArray) {
    const suggestionsList = document.getElementById('suggestions-list');
    if (!suggestionsList) return;
    suggestionsList.innerHTML = '';

    if (!AppState.currentPlantProfile) {
        const li = document.createElement('li');
        li.textContent = "Select a plant profile to see recommendations.";
        li.className = 'no-suggestions';
        suggestionsList.appendChild(li);
        return;
    }
    
    if (!suggestionsArray || suggestionsArray.length === 0) {
        const li = document.createElement('li');
        li.textContent = `Recommendations for ${AppState.currentPlantProfile.displayName} will appear once sensor data is processed.`;
        li.className = 'no-suggestions';
        suggestionsList.appendChild(li);
        return;
    }
    
    suggestionsArray.forEach(suggestion => {
        const li = document.createElement('li');
        li.textContent = suggestion.text;
        if (suggestion.type) li.className = suggestion.type;
        suggestionsList.appendChild(li);
    });
}

/**
 * Updates the suggestions display based on current state
 */
export function updateSuggestionsDisplay() {
    if (AppState.currentSensorData && AppState.currentPlantProfile) {
        const suggestions = generateSuggestions(AppState.currentSensorData, AppState.currentPlantProfile);
        displaySuggestions(suggestions);
    } else {
        displaySuggestions([]);
    }
}