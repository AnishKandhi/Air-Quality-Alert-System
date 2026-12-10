# Air-Quality-Alert-System

**Project Description**

I built an air quality monitor and alert device for a local business office. The device uses an **ESP32** microcontroller to read data from the **SCD40** sensor and stream the room's current **CO2** (ppm), **humidity** (%), and **temperature** (Celsius) to a live web server (backed by a **Supabase** database), which displays environmental samples from a past user-specified window of time on a live **graph**. The graph updates dynamically when a new sample is read from
the sensor and streamed to the database. 

The results were also displayed on a **96" I2C OLED** screen. When poor air quality is detected, the ESP32 sends a **push** **notification** to the user's phone over the app **ntfy.sh** with the **payload** details through an HTTP **API**
request. I manually calibrated the sensor readings using **Forced Recalibration (FRC)**, where I exposed it to fresh air to calculate the offset instead of automatically calibrating based on past readings.

After prototyping, I designed a **printed circuit board** in **CAD** by connecting custom through-hole footprints for each component via copper traces and soldered the components onto the bare board, so it was ready for real-world deployment.

**System Architecture**

1. ESP32 periodically (every 5 seconds) reads CO2, humidity, and temperature from the calibrated SCD40 sensor.
2. The ESP32 streams these samples to my Supabase database via an HTTP **POST** request in **JSON** format, where the columns of the table are the same as the keys in the payload (CO2, temp, hum). The device key is specified so that the request can get through my **row-level** security settings.
3. The front-end JavaScript script periodically (every 2 seconds) checks for a new entry in the Supabase table and updates the statistics displayed and graphs, along with the timestamps. The database
   saves all entries permanently.
5. The ESP32 also writes the sample readings to the OLED screen over the I2C protocol (same bus as the SCD40 sensor).
6. If the samples cross a safe threshold, an alert (push notification) is sent to the user's phone through an HTTP POST JSON request to ntfy.sh

**PCB Design**

