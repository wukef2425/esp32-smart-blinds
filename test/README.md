# Tests

Run the controller scenarios on the host without hardware or Arduino dependencies:

```sh
c++ -std=c++11 -Wall -Wextra -Werror -Iinclude src/controller.cpp test/controller_test.cpp -o /tmp/esp32-blinds-controller-test
/tmp/esp32-blinds-controller-test
```

After `pio run` has installed the pinned ArduinoJson dependency, run the response parser scenarios:

```sh
c++ -std=c++11 -Wall -Wextra -Werror -Iinclude -I.pio/libdeps/esp32dev/ArduinoJson/src src/weather_response.cpp test/weather_response_test.cpp -o /tmp/esp32-blinds-weather-test
/tmp/esp32-blinds-weather-test
```

These cover temperature hysteresis, sunrise/sunset boundaries, night priority, sensor
faults, unsynchronized clocks, cached/expired/malformed solar data, fallback hours,
DST transitions, response validation, and suppression of repeated servo writes.
The controller test substitutes servo and log outputs. Physical travel, live API/TLS
behavior, and scheduling still require integration checks on the board.
