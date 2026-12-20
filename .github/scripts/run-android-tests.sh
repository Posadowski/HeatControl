#!/usr/bin/env bash
set -euo pipefail

test_targets_file="build-android/android-test-targets.txt"

if [[ ! -s "$test_targets_file" ]]; then
    echo "Android test targets file is missing or empty: $test_targets_file"
    exit 1
fi

while IFS= read -r test_target; do
    [[ -n "$test_target" ]] || continue

    echo "Running Android tests: $test_target"

    gradle_project="$PWD/build-android/android-build-$test_target"

    apk=$(find "$gradle_project" \
        -type f \
        -path '*/outputs/apk/debug/*' \
        -name "android-build-${test_target}-debug.apk" \
        -print -quit)

    if [[ -z "$apk" ]]; then
        echo "APK not found for $test_target"
        exit 1
    fi

    echo "APK: $apk"

    "$QT_HOST_PATH/bin/androidtestrunner" \
        --path "$gradle_project" \
        --make "cmake --build $PWD/build-android --target ${test_target}_make_apk --parallel" \
        --apk "$apk" \
        --serial emulator-5554 \
        --show-logcat

done < "$test_targets_file"
