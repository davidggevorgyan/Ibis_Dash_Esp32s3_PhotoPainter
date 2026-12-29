#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
c++ -std=c++17 -Wall -Werror -Ifirmware tests/test_version_logic.cpp -o build/test_version_logic
build/test_version_logic
c++ -std=c++17 -Wall -Werror -Ifirmware tests/test_token_logic.cpp -o build/test_token_logic
build/test_token_logic
c++ -std=c++17 -Wall -Werror -Ifirmware tests/test_activity_logic.cpp -o build/test_activity_logic
build/test_activity_logic
c++ -std=c++17 -Wall -Werror -Ifirmware tests/test_year_logic.cpp -o build/test_year_logic
build/test_year_logic
c++ -std=c++17 -Wall -Werror -Ifirmware tests/test_power_logic.cpp -o build/test_power_logic
build/test_power_logic
c++ -std=c++17 -Wall -Werror -Ifirmware tests/test_settings_logic.cpp -o build/test_settings_logic
build/test_settings_logic
c++ -std=c++17 -Wall -Werror -Ifirmware tests/test_timezone_logic.cpp -o build/test_timezone_logic
build/test_timezone_logic
c++ -std=c++17 -Wall -Werror -Ifirmware tests/test_strava_paging.cpp -o build/test_strava_paging
build/test_strava_paging
c++ -std=c++17 -Wall -Werror -Ifirmware tests/test_dashboard_logic.cpp -o build/test_dashboard_logic
build/test_dashboard_logic
c++ -std=c++17 -Wall -Werror -Ifirmware tests/test_stat_logic.cpp -o build/test_stat_logic
build/test_stat_logic
c++ -std=c++17 -Wall -Werror -Itests/fake -Ifirmware tests/test_settings_store.cpp firmware/settings_store.cpp -o build/test_settings_store
build/test_settings_store
python3 -m unittest discover -s tests -p 'test_*.py'
