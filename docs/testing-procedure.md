# Bench checks

1. With the MPU6050 stationary, check that RMS acceleration is low. Tilt the board and hold it still. The reading should settle after the next full window.
2. Move the board gently and compare the new readings against the resting baseline. Set WARN_G and CRIT_G from repeated measurements at comparable operating speeds and mounting locations.
3. Set PULSES_PER_REV to the number of falling CLK edges per revolution. At 20 pulses per revolution, a clean 20 Hz input should read 60 RPM. Mechanical bounce can inflate the count. Use a conditioned pulse source for repeatable results. The encoder measures speed only. A disconnected encoder may look stopped.
4. Temporarily lower CRIT_C below room temperature to trigger a critical alarm. Press the encoder switch to acknowledge it. Check that the LED remains on. Restore the threshold after testing.
5. With power removed, disconnect the DHT data wire. Restart and check for a DHT fault. Repeat for the MPU6050. Reconnect only with power off.
6. If cloud logging is enabled, compare the six fields with serial output. Interrupt Wi-Fi and verify that the local display continues updating.

## Verification scope

Desktop C++ tests with mocked hardware checked the RMS calculation against a synthetic 10 Hz sine wave of 0.1 g peak plus constant gravity. Expected RMS was about 0.07071 g. Tests also covered 60 RPM, warning and critical thresholds, alarm acknowledgement and missing sensor indications. ESP32 compilation, physical readings and live ThingSpeak updates still require verification.
