
import os
import time
from datetime import datetime, timezone

import firebase_admin
import joblib
import numpy as np
import pandas as pd
from firebase_admin import credentials, db

# -------------------------------
# 1. Firebase configuration
# -------------------------------

DATABASE_URL = (
    "https://gearbyte-team-default-rtdb.firebaseio.com"
)

CREDENTIALS_PATH = os.environ.get(
    "GOOGLE_APPLICATION_CREDENTIALS"
)

if not CREDENTIALS_PATH:
    raise RuntimeError(
        "GOOGLE_APPLICATION_CREDENTIALS is not set. "
        "Set it to your service-account JSON file path."
    )

if not os.path.exists(CREDENTIALS_PATH):
    raise FileNotFoundError(
        f"Firebase credentials file not found: "
        f"{CREDENTIALS_PATH}"
    )

cred = credentials.Certificate(CREDENTIALS_PATH)

if not firebase_admin._apps:
    firebase_admin.initialize_app(
        cred,
        {"databaseURL": DATABASE_URL}
    )

# -------------------------------
# 2. Load the trained AI model
# -------------------------------

MODEL_PATH = "mineguard_model.joblib"

saved = joblib.load(MODEL_PATH)

model = saved["model"]
features = saved["features"]

baseline_scores = np.asarray(
    saved["baseline_scores"],
    dtype=float
)

if baseline_scores.size == 0:
    raise ValueError("The model has no baseline scores.")

# -------------------------------
# 3. Firebase database paths
# -------------------------------

sensor_ref = db.reference("telemetry/live")

# Separate output path. Does not overwrite sensor data.
result_ref = db.reference("ai_results/latest")

last_signature = None

print("=" * 45)
print("       MINEGUARD LIVE AI")
print("=" * 45)
print("Model loaded successfully.")
print("Sensor path: telemetry/live")
print("Output path: ai_results/latest")
print("Press Ctrl+C to stop.\n")

# -------------------------------
# 4. Analyse live readings
# -------------------------------

while True:
    try:
        data = sensor_ref.get()

        if not isinstance(data, dict):
            print("Waiting for sensor readings...")
            time.sleep(2)
            continue

        # Check that all model features are available
        missing = [
            field for field in features
            if data.get(field) is None
        ]

        if missing:
            print("Missing sensor fields:", missing)
            time.sleep(2)
            continue

        try:
            row = {
                field: float(data[field])
                for field in features
            }
        except (TypeError, ValueError):
            print("Invalid sensor value. Skipping reading.")
            time.sleep(2)
            continue

        # Reject NaN and infinite readings
        if not np.isfinite(list(row.values())).all():
            print("Non-finite sensor value. Skipping.")
            time.sleep(2)
            continue

        signature = (
            str(data.get("timestamp")),
            tuple(row[field] for field in features)
        )

        # Do not process the same reading repeatedly
        if signature == last_signature:
            time.sleep(2)
            continue

        # Preserve the feature names used during training
        values = pd.DataFrame(
            [row],
            columns=features
        )

        # Isolation Forest prediction:
        # -1 = anomaly, 1 = inlier
        prediction = int(model.predict(values)[0])

        raw_score = float(
            -model.decision_function(values)[0]
        )

        # Relative percentile against the training baseline.
        # This is NOT the probability of a collapse.
        score = float(
            100 * np.mean(baseline_scores <= raw_score)
        )
        score = round(score, 1)

        anomaly_detected = prediction == -1

        result = {
            "source_timestamp": data.get("timestamp"),
            "processed_at": datetime.now(
                timezone.utc
            ).isoformat(),
            "anomaly_score": score,
            "anomaly_detected": anomaly_detected,
            "status": (
                "REVIEW_REQUIRED"
                if anomaly_detected
                else "NO_ANOMALY_DETECTED"
            ),
            "score_description": (
                "Relative anomaly percentile; "
                "not a probability of collapse"
            ),
            "sensor_values": row,
            "operator_review_required": anomaly_detected
        }

        # Write only to the separate AI results path
        result_ref.set(result)

        last_signature = signature

        print(
            f"Timestamp: {data.get('timestamp')} | "
            f"Score: {score}/100 | "
            f"Anomaly: {anomaly_detected} | "
            f"Status: {result['status']}"
        )

        time.sleep(2)

    except KeyboardInterrupt:
        print("\nMineGuard AI stopped.")
        break

    except Exception as exc:
        print(f"Processing error: {exc}")
        time.sleep(5)
