#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
python3 tests/test_assets.py
python3 tests/test_dialog_assets.py
python3 tests/test_dialog_font_mapping.py
python3 tests/test_dialog_layout.py
${CXX:-g++} -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_grid.cpp -o /tmp/rpgcore_test_grid
/tmp/rpgcore_test_grid
${CXX:-g++} -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_dialog_text.cpp -o /tmp/rpgcore_test_dialog_text
/tmp/rpgcore_test_dialog_text
printf 'All standalone tests PASSED\n'
