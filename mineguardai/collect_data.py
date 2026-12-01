
import time
import os
import pandas as pd
import firebase_admin
from firebase_admin import credentials, db

DATABASE_URL = (
    "replace this with your firebase realtime database link"
)

cred_path = os.environ["GOOGLE_APPLICATION_CREDENTIALS"]

cred = credentials.Certificate(cred_path)
firebase_admin.initialize_app(cred, {
    "databaseURL": DATABASE_URL
})

sensor_ref = db.reference("telemetry/live")
csv_file = "sensor_history.csv"

fields = [
    "timestamp", "gas", "temp", "hum",
    "tiltX", "tiltY", "vib"
]

previous_timestamp = None

print("Collecting readings. Press Ctrl+C to stop.")

while True:
    try:
        data = sensor_ref.get()

        if not isinstance(data, dict):
            print("No sensor data available.")
            time.sleep(2)
            continue

        timestamp = data.get("timestamp")

        if timestamp is None or timestamp == previous_timestamp:
            time.sleep(2)
            continue

        row = {"timestamp": timestamp}

        for field in fields[1:]:
            value = data.get(field)
            if value is None:
                raise ValueError(f"Missing sensor field: {field}")
            row[field] = float(value)

        frame = pd.DataFrame([row], columns=fields)
        frame.to_csv(
            csv_file,
            mode="a",
            header=not os.path.exists(csv_file),
            index=False
        )

        previous_timestamp = timestamp
        print("Saved:", row)

    except KeyboardInterrupt:
        print("\nCollection stopped.")
        break
    except Exception as exc:
        print("Read error:", exc)

    time.sleep(2)
