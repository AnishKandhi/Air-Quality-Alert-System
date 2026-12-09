**I2C OLED, WiFi, and SCD40 Sensor Setup**

To display the SCD40 environmental readings on the OLED screen, I need to specify the screen width and height (128 x 64 pixels) so the ESP32 can allocate memory for the display
and know where the edges are. 

<img width="320" height="121" alt="image" src="https://github.com/user-attachments/assets/73baf2f9-36da-4ff0-abcf-623f47f0bb0b" />

Because a WiFi connection can fail on the first try, I made sure to retry up to 20 times until it connected, giving it a low power of 11 dBm (less than the max of 19.5 dBm) to ensure
the ESP32 does not draw too much current and brown out the USB cable & breadboard. I also added a half-second delay between attempts.

<img width="629" height="508" alt="image" src="https://github.com/user-attachments/assets/ad0a9ef9-c180-459b-b83f-caa499976460" />

To initialize the OLED display, I passed in the screen width and height and Wire, which connects the ESP32 to the OLED screen over the I2C Bus. I also initialized the SCD40 sensor using the Sensiron
library.

<img width="708" height="63" alt="image" src="https://github.com/user-attachments/assets/20b98585-edfa-40b3-899d-3cecbc1a60f5" />

Because the SCD40's auto-calibration setting assumes that it sees fresh air every 7 days and takes the lowest reading over the week as the baseline, I turned auto-calibration off
it would be in a closed office space the whole time, and manually calibrated its readings myself by exposing it to fresh air for an hour.

<img width="455" height="47" alt="image" src="https://github.com/user-attachments/assets/df96bbdd-70ce-408d-a375-732c95ea37ec" />


**Database Logging**

I created an HTTP client to send the HTTP request containing the **CO2**, **temperature**, and **humidity** statistics to the **Supabase** database over a secure network. I first pointed the
HTTP client towards the URL of my Supabase database. The Supabase API route requires headers for the **content type (JSON)**, my database's **API Anon Key**, and my **preferred response type**.
I then created the payload (message) with the environmental data. Because the HTTP request must be in JSON format, I needed double quotes around each key (co2, temp, hum), commas between each entry,
and curly braces around the message.

I used the **POST()** method to send the payload to the database, and checked if the response was 201 to see if the message was properly received by Supabase.

<img width="659" height="641" alt="image" src="https://github.com/user-attachments/assets/477c040e-5746-4c10-994b-b5a3034579e3" />


**Database Results**

<img width="602" height="791" alt="image" src="https://github.com/user-attachments/assets/b2ec2b90-ec42-4f74-8141-ada565448e91" />

**Alert Action**

Like the Supabase **payload**, sending an alert to the user's phone over the app ntsy.sh required me to use an HTTP client and point it at the URL https://ntfy.sh.
The only header ntsy.sh requires for its API endpoint is the content type (JSON). To format the payload as a JSON HTTP) request, I had to put double quotes around both the keys (topic, title, priority, tags,
message) defined by the ntsy.sh API, and its string values, with a comma between entries. I then sent the POST HTTP request and listened for a valid response of 200.

<img width="1336" height="700" alt="image" src="https://github.com/user-attachments/assets/044079e6-5c0d-46e5-aea0-3cb6fd23f5e2" />

Since the SDA and SCL pins on the OLED screen and SCD40 sensor were connected to GPIO pins 21 and 22, I initialized the Wire for those pins. I also continuously initialized and pointed the display
at the OLED address Ox3C until it connected.

<img width="609" height="186" alt="image" src="https://github.com/user-attachments/assets/01a45c3d-4cd8-47e6-8816-ce3114f93044" />

After creating the methods, I checked if the sensor was ready to be read (meaning it accepted the ESP32's **flag**). If the samples were valid, I logged them to the Supabase database.

<img width="620" height="340" alt="image" src="https://github.com/user-attachments/assets/510d5d0b-47c1-44da-a110-11b810793489" />

To avoid spamming the user's phone with alerts when quality is poor, I only had an alert sent every **15** minutes. To do this, I took the difference between the current time and the last time
an alert was sent, and checked if it was greater than or equal to the threshold (**15 * 60 * 60 milliseconds**). 

<img width="625" height="261" alt="image" src="https://github.com/user-attachments/assets/8667bdf6-e8cd-4490-846e-edb118317f7d" />

**Samples Display**

I then displayed the results on the I2C OLED Screen by writing to the Bus.

<img width="657" height="565" alt="image" src="https://github.com/user-attachments/assets/4978c6a8-dd07-4895-8299-b34f88f4b0b1" />
