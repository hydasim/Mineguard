
import joblib
import pandas as pd
from sklearn.ensemble import IsolationForest

FEATURES = [
    "gas", "temp", "hum", "tiltX", "tiltY", "vib"
]

data = pd.read_csv("sensor_history.csv")
X = data[FEATURES].apply(
    pd.to_numeric, errors="coerce"
).dropna()

if len(X) < 200:
    raise ValueError(
        "Collect at least 200 valid readings before training."
    )

model = IsolationForest(
    n_estimators=200,
    contamination=0.03,
    random_state=42
)

model.fit(X)

# Calibrate a relative anomaly-score reference
# using the collected baseline readings.
baseline_scores = -model.decision_function(X)

joblib.dump({
    "model": model,
    "features": FEATURES,
    "baseline_scores": baseline_scores
}, "mineguard_model.joblib")

print(f"Trained using {len(X)} readings.")
print("Saved mineguard_model.joblib")
print("This is an anomaly detector, not a collapse predictor.")
