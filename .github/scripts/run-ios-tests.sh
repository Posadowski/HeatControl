#!/usr/bin/env bash
set -euo pipefail

test_targets_file="build-ios/test-targets.txt"

if [[ ! -s "$test_targets_file" ]]; then
    echo "iOS test targets file is missing or empty: $test_targets_file"
    exit 1
fi

# Find an available iPhone simulator.
SIMULATOR_ID="$(
    xcrun simctl list devices available -j |
    python3 -c '
import json
import sys

data = json.load(sys.stdin)

for runtime, devices in data["devices"].items():
    if "iOS" not in runtime:
        continue

    for device in devices:
        if device["isAvailable"] and device["name"].startswith("iPhone"):
            print(device["udid"])
            sys.exit(0)

sys.exit("No available iPhone simulator found.")
'
)"

echo "Selected simulator: $SIMULATOR_ID"

# Boot the simulator.
xcrun simctl boot "$SIMULATOR_ID" 2>/dev/null || true
xcrun simctl bootstatus "$SIMULATOR_ID" -b

# Install and run one test application.
run_test() {
    local test_target="$1"
    local app_path
    local bundle_id
    local log_file

    app_path="$(find build-ios \
        -type d \
        -name "${test_target}.app" \
        -print -quit)"

    if [[ -z "$app_path" ]]; then
        echo "Test application not found: $test_target"
        return 1
    fi

    bundle_id="$(
        /usr/libexec/PlistBuddy \
            -c 'Print :CFBundleIdentifier' \
            "$app_path/Info.plist"
    )"

    log_file="$(mktemp)"

    echo
    echo "========================================"
    echo "Running tests: $test_target"
    echo "Application: $app_path"
    echo "Bundle ID: $bundle_id"
    echo "========================================"

    xcrun simctl install "$SIMULATOR_ID" "$app_path"

    xcrun simctl launch \
        --console-pty \
        --terminate-running-process \
        "$SIMULATOR_ID" \
        "$bundle_id" 2>&1 | tee "$log_file"

    if ! grep -Eq 'Totals: [1-9][0-9]* passed, 0 failed,' "$log_file"; then
        echo "Tests did not complete successfully: $test_target"
        echo "No report confirming success was found."
        rm -f "$log_file"
        return 1
    fi

    echo "Tests completed successfully: $test_target"

    rm -f "$log_file"
}

# Run all test applications listed by CMake.
while IFS= read -r test_target; do
    [[ -n "$test_target" ]] || continue
    run_test "$test_target"
done < "$test_targets_file"

echo
echo "All iOS tests completed successfully."
