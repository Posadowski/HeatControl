import QtQuick
import QtTest

TestCase {
    id: testCase
    name: "DashboardPageTest"

    visible: true
    width: Math.min(Screen.width, 900)
    height: 600
    when: windowShown

    property var theme
    property var page

    function init() {
        testSetup.reset()
        const themeComponent = Qt.createComponent(
            Qt.resolvedUrl("../../qml/Theme.qml")
        )
        compare(themeComponent.status, Component.Ready,
                themeComponent.errorString())

        theme = createTemporaryObject(themeComponent, testCase)
        verify(theme !== null)

        const pageComponent = Qt.createComponent(
            Qt.resolvedUrl("../../qml/pages/DashboardPage.qml")
        )
        compare(pageComponent.status, Component.Ready,
                pageComponent.errorString())

        page = createTemporaryObject(pageComponent, testCase, {
            "theme": theme,
            "width": testCase.width,
            "height": testCase.height
        })
        verify(page !== null)
        verify(waitForRendering(page))
    }

    function clickButton(button) {
        verify(button !== null)

        const flick = findChild(page, "dashboardFlickable")
        verify(flick !== null)

        verify(waitForPolish(testCase.Window.window))

        const buttonTop = button.mapToItem(flick.contentItem, 0, 0)

        verify(button.height <= flick.height,
               "button is taller than the visible Flickable area")

        const targetY = Math.max(
            0,
            Math.min(
                buttonTop.y,
                flick.contentHeight - flick.height
            )
        )

        flick.contentY = targetY

        verify(waitForPolish(testCase.Window.window))

        const topLeft = button.mapToItem(flick, 0, 0)
        const bottomRight = button.mapToItem(
            flick,
            button.width,
            button.height
        )

        verify(topLeft.x >= 0 && bottomRight.x <= flick.width,
               "button is outside the visible Flickable area (x)")

        verify(topLeft.y >= 0 && bottomRight.y <= flick.height,
               "button is outside the visible Flickable area (y)")

        const center = button.mapToItem(
            testCase,
            button.width / 2,
            button.height / 2
        )

        verify(center.x >= 0 && center.x < testCase.width,
               "button outside window (x)")
        verify(center.y >= 0 && center.y < testCase.height,
               "button outside window (y)")

        mouseMove(button, button.width / 2, button.height / 2)
        mouseClick(button, button.width / 2, button.height / 2)
    }

    function test_displaysDeviceStatus() {
        testSetup.simulateNormalStatus()

        tryCompare(appController, "statusAvailable", true)

        compare(appController.temperature, 42.5)
        compare(appController.targetTemperature, 65.0)
        compare(appController.heaterEnabled, true)
        compare(appController.sensorOk, true)

        compare(page.connectionStatus, "Connected")
        verify(page.temperatureDisplay.indexOf("42.50") !== -1)
        verify(page.targetTemperatureDisplay.indexOf("65.00") !== -1)
        verify(page.heaterStatusDisplay.indexOf("On") !== -1)
    }

    function test_initialState() {
        compare(appController.statusAvailable, false)

        compare(page.connectionStatus, "Waiting for data...")
        verify(page.temperatureDisplay.indexOf("invalid reading") !== -1)
        verify(page.targetTemperatureDisplay.indexOf("0.00") !== -1)
        verify(page.heaterStatusDisplay.indexOf("Off") !== -1)
        const statusText = findChild(page, "connectionStatusText")
        verify(statusText !== null)
        compare(statusText.text, "Waiting for data...")
    }

    function test_readStatusButtonRequestsStatus() {
        compare(testSetup.requestCount(), 0)

        const button = findChild(page, "requestButton")
        verify(button !== null)

        clickButton(button)

        compare(testSetup.requestCount(), 1)
    }

    function test_monitoringButtonTogglesMonitoring() {
        compare(appController.monitoring, false)

        const button = findChild(page, "monitoringButton")
        verify(button !== null)

        clickButton(button)

        compare(appController.monitoring, true)
        compare(button.text, "Stop monitoring")

        clickButton(button)

        compare(appController.monitoring, false)
        compare(button.text, "Resume monitoring")
    }

    function test_increaseTemperatureButton() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "increaseTemperatureButton")
        verify(button !== null)
        verify(button.enabled)

        clickButton(button)

        compare(page.targetTemperatureText, "65.50")
    }

    function test_decreaseTemperatureButton() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "decreaseTemperatureButton")
        verify(button !== null)
        verify(button.enabled)

        clickButton(button)

        compare(page.targetTemperatureText, "64.50")
    }

    function test_applyTemperatureButton() {
        testSetup.simulateNormalStatus()

        page.targetTemperatureText = "72.50"

        const button = findChild(page, "applyTemperatureButton")
        verify(button !== null)
        verify(button.enabled)

        compare(testSetup.setTargetTemperatureCount(), 0)

        clickButton(button)

        compare(testSetup.setTargetTemperatureCount(), 1)
        compare(testSetup.lastTargetTemperature(), 72.5)
        verify(appController.commandPending)
    }

    function test_heaterButtonStartsHeater() {
        testSetup.simulateHeaterOffStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)
        verify(button.enabled)

        compare(testSetup.startHeaterCount(), 0)

        clickButton(button)

        compare(testSetup.startHeaterCount(), 1)
        compare(testSetup.stopHeaterCount(), 0)
        verify(appController.commandPending)
    }

    function test_heaterButtonStopsHeater() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)
        verify(button.enabled)

        compare(testSetup.stopHeaterCount(), 0)

        clickButton(button)

        compare(testSetup.stopHeaterCount(), 1)
        compare(testSetup.startHeaterCount(), 0)
        verify(appController.commandPending)
    }

    function test_controlsDisabledWhileCommandPending() {
        testSetup.simulateNormalStatus()

        const heaterButton = findChild(page, "heaterButton")
        const decreaseButton = findChild(page, "decreaseTemperatureButton")
        const increaseButton = findChild(page, "increaseTemperatureButton")
        const applyButton = findChild(page, "applyTemperatureButton")
        const input = findChild(page, "targetTemperatureInput")

        verify(heaterButton !== null)
        verify(decreaseButton !== null)
        verify(increaseButton !== null)
        verify(applyButton !== null)
        verify(input !== null)

        input.text = "66"
        input.textEdited()

        verify(heaterButton.enabled)
        verify(decreaseButton.enabled)
        verify(increaseButton.enabled)
        verify(applyButton.enabled)
        verify(input.enabled)

        clickButton(heaterButton)

        verify(appController.commandPending)

        verify(!heaterButton.enabled)
        verify(!decreaseButton.enabled)
        verify(!increaseButton.enabled)
        verify(!applyButton.enabled)
        verify(!input.enabled)

        testSetup.simulateCommandFinished(true)

        tryCompare(appController, "commandPending", false)

        verify(heaterButton.enabled)
        verify(decreaseButton.enabled)
        verify(increaseButton.enabled)
        verify(applyButton.enabled)
        verify(input.enabled)
    }

    function test_applyTemperatureButtonDisabledForInvalidValues() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "applyTemperatureButton")
        verify(button !== null)

        page.targetTemperatureText = ""
        verify(!button.enabled)

        page.targetTemperatureText = "abc"
        verify(!button.enabled)

        page.targetTemperatureText = "-20.01"
        verify(!button.enabled)

        page.targetTemperatureText = "105.01"
        verify(!button.enabled)
    }

    function test_applyTemperatureButtonEnabledAtTemperatureLimits() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "applyTemperatureButton")
        verify(button !== null)

        page.targetTemperatureText = "-20"
        verify(button.enabled)

        page.targetTemperatureText = "105"
        verify(button.enabled)
    }

    function test_settingsButtonEmitsOpenSettings() {
        const button = findChild(page, "settingsButton")
        verify(button !== null)

        const spy = Qt.createQmlObject(
            'import QtTest; SignalSpy { signalName: "openSettings" }',
            page
        )

        verify(spy !== null)
        spy.target = page

        clickButton(button)

        compare(spy.count, 1)

        spy.destroy()
    }

    function test_displaysCommandError() {
        testSetup.simulateHeaterOffStatus()

        const heaterButton = findChild(page, "heaterButton")
        const errorText = findChild(page, "commandErrorText")

        verify(heaterButton !== null)
        verify(errorText !== null)

        clickButton(heaterButton)

        verify(appController.commandPending)

        testSetup.simulateCommandFinished(
            false,
            "Failed to start heater"
        )

        verify(!appController.commandPending)
        compare(appController.commandError, "Failed to start heater")

        verify(errorText.visible)
        compare(errorText.text, "Failed to start heater")
    }

    function test_commandErrorClearedAfterSuccessfulCommand() {
        testSetup.simulateHeaterOffStatus()

        const heaterButton = findChild(page, "heaterButton")
        const errorText = findChild(page, "commandErrorText")

        verify(heaterButton !== null)
        verify(errorText !== null)

        // First command fails.
        clickButton(heaterButton)

        testSetup.simulateCommandFinished(
            false,
            "Failed to start heater"
        )

        compare(appController.commandError, "Failed to start heater")
        verify(errorText.visible)

        // Second command succeeds.
        clickButton(heaterButton)

        verify(appController.commandPending)

        testSetup.simulateCommandFinished(true)

        compare(appController.commandError, "")
        verify(!errorText.visible)
    }

    function test_commandErrorInitiallyHidden() {
        const errorText = findChild(page, "commandErrorText")

        verify(errorText !== null)
        compare(appController.commandError, "")
        verify(!errorText.visible)
    }

    function test_connectionStatusBecomesStale() {
        testSetup.setStatusTimeout(100)
        testSetup.simulateNormalStatus()

        const statusText = findChild(page, "connectionStatusText")

        verify(statusText !== null)
        compare(statusText.text, "Connected")

        tryCompare(statusText, "text", "No recent updates", 1000)

        verify(appController.statusStale)
    }

    function test_connectionStatusRecoversAfterStale() {
        testSetup.setStatusTimeout(100)
        testSetup.simulateNormalStatus()

        const statusText = findChild(page, "connectionStatusText")
        verify(statusText !== null)

        tryCompare(statusText, "text", "No recent updates", 1000)
        verify(appController.statusStale)

        testSetup.simulateNormalStatus()

        compare(statusText.text, "Connected")
        verify(!appController.statusStale)
    }

    function test_communicationErrorInitiallyHidden() {
        const errorText = findChild(page, "communicationErrorText")

        verify(errorText !== null)
        compare(appController.errorMessage, "")
        verify(!errorText.visible)
    }

    function test_displaysCommunicationError() {
        const errorText = findChild(page, "communicationErrorText")

        verify(errorText !== null)
        verify(!errorText.visible)

        testSetup.simulateCommunicationError("Connection refused")

        compare(appController.errorMessage, "Connection refused")
        verify(errorText.visible)
        compare(errorText.text, "Connection refused")
    }

    function test_communicationErrorClearedAfterStatusReceived() {
        testSetup.simulateCommunicationError("Connection refused")

        const errorText = findChild(page, "communicationErrorText")

        verify(errorText !== null)
        verify(errorText.visible)
        compare(errorText.text, "Connection refused")

        testSetup.simulateNormalStatus()

        compare(appController.errorMessage, "")
        verify(!errorText.visible)
    }

    function test_readStatusButtonAfterCommunicationError() {
        testSetup.simulateCommunicationError("Connection refused")

        const button = findChild(page, "requestButton")

        verify(button !== null)
        compare(testSetup.requestCount(), 0)

        clickButton(button)

        compare(testSetup.requestCount(), 1)
    }

    function test_readStatusButtonWorksWhileMonitoring() {
        const monitoringButton = findChild(page, "monitoringButton")
        const requestButton = findChild(page, "requestButton")

        verify(monitoringButton !== null)
        verify(requestButton !== null)

        clickButton(monitoringButton)

        verify(appController.monitoring)

        const requestCountBefore = testSetup.requestCount()

        clickButton(requestButton)

        compare(testSetup.requestCount(), requestCountBefore + 1)
    }

    function test_heaterCanBeStoppedWhenStatusIsStale() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)
        verify(button.enabled)
        verify(appController.heaterEnabled)

        testSetup.setStatusTimeout(100)

        tryCompare(appController, "statusStale", true, 1000)

        verify(button.enabled)
        compare(button.text, "Stop heater")

        clickButton(button)

        compare(testSetup.stopHeaterCount(), 1)
    }

    function test_heaterButtonCanStopHeaterWhenSensorHasError() {
        testSetup.simulateSensorErrorStatus()

        const button = findChild(page, "heaterButton")

        verify(button !== null)
        verify(appController.heaterEnabled)
        verify(!appController.sensorOk)
        verify(button.enabled)

        clickButton(button)

        compare(testSetup.stopHeaterCount(), 1)
    }

    function test_heaterButtonDisabledWhenSensorHasError() {
        testSetup.simulateSensorErrorHeaterOffStatus()

        const button = findChild(page, "heaterButton")

        verify(button !== null)
        verify(!appController.heaterEnabled)
        verify(!appController.sensorOk)

        verify(!button.enabled)

        clickButton(button)

        compare(testSetup.startHeaterCount(), 0)
    }

    function test_heaterButtonDisabledWithoutStatus() {
        const button = findChild(page, "heaterButton")

        verify(button !== null)
        verify(!appController.statusAvailable)
        verify(!button.enabled)

        clickButton(button)

        compare(testSetup.startHeaterCount(), 0)
        compare(testSetup.stopHeaterCount(), 0)
    }

    function test_heaterButtonEnabledAfterStatusRecovery() {
        testSetup.setStatusTimeout(100)
        testSetup.simulateHeaterOffStatus()

        const button = findChild(page, "heaterButton")

        verify(button !== null)
        verify(button.enabled)

        tryCompare(appController, "statusStale", true, 1000)
        verify(!button.enabled)

        testSetup.simulateNormalStatus()

        tryCompare(appController, "statusStale", false, 1000)
        verify(button.enabled)
    }

    function test_heaterCanBeStartedAgainAfterStopping() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "heaterButton")

        verify(button !== null)

        clickButton(button)
        testSetup.simulateCommandFinished(true)
        testSetup.simulateHeaterOffStatus()

        tryCompare(button, "text", "Start heater")
        verify(button.enabled)

        clickButton(button)

        compare(testSetup.startHeaterCount(), 1)
        compare(testSetup.stopHeaterCount(), 1)
    }

    function test_increaseTemperatureButtonDisabledAtMaximum() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "increaseTemperatureButton")
        const input = findChild(page, "targetTemperatureInput")

        verify(button !== null)
        verify(input !== null)

        input.text = "105"
        input.textEdited()

        compare(page.targetTemperatureText, "105")

        verify(!button.enabled)
    }

    function test_decreaseTemperatureButtonDisabledAtMinimum() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "decreaseTemperatureButton")
        const input = findChild(page, "targetTemperatureInput")

        verify(button !== null)
        verify(input !== null)

        input.text = "-20"
        input.textEdited()

        compare(page.targetTemperatureText, "-20")

        verify(!button.enabled)
    }

    function test_increaseTemperatureButtonEnabledBelowMaximum() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "increaseTemperatureButton")
        const input = findChild(page, "targetTemperatureInput")

        verify(button !== null)
        verify(input !== null)

        input.text = "104.5"
        input.textEdited()

        compare(page.targetTemperatureText, "104.5")
        verify(button.enabled)
    }

    function test_decreaseTemperatureButtonEnabledAboveMinimum() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "decreaseTemperatureButton")
        const input = findChild(page, "targetTemperatureInput")

        verify(button !== null)
        verify(input !== null)

        input.text = "-19.5"
        input.textEdited()

        compare(page.targetTemperatureText, "-19.5")
        verify(button.enabled)
    }

    function test_temperatureAdjustmentButtonsEnabledAfterStatusRecovery() {
        testSetup.setStatusTimeout(100)
        testSetup.simulateNormalStatus()

        const increaseButton = findChild(page, "increaseTemperatureButton")
        const decreaseButton = findChild(page, "decreaseTemperatureButton")
        const input = findChild(page, "targetTemperatureInput")

        verify(increaseButton !== null)
        verify(decreaseButton !== null)
        verify(input !== null)

        verify(increaseButton.enabled)
        verify(decreaseButton.enabled)
        verify(input.enabled)

        tryCompare(appController, "statusStale", true, 1000)

        verify(!increaseButton.enabled)
        verify(!decreaseButton.enabled)
        verify(!input.enabled)

        testSetup.simulateNormalStatus()

        tryCompare(appController, "statusStale", false, 1000)

        verify(increaseButton.enabled)
        verify(decreaseButton.enabled)
        verify(input.enabled)
    }

    function test_temperatureInputDisabledWhenSensorHasError() {
        testSetup.simulateSensorErrorHeaterOffStatus()

        const input = findChild(page, "targetTemperatureInput")

        verify(input !== null)
        verify(!input.enabled)
    }

    function test_applyTemperatureButtonDisabledWhenSensorHasError() {
        testSetup.simulateSensorErrorHeaterOffStatus()

        const button = findChild(page, "applyTemperatureButton")

        verify(button !== null)
        verify(!button.enabled)

        compare(testSetup.setTargetTemperatureCount(), 0)
    }

    function test_applyTemperatureButtonEnabledAfterSensorRecovery() {
        testSetup.simulateSensorErrorHeaterOffStatus()

        const input = findChild(page, "targetTemperatureInput")
        const button = findChild(page, "applyTemperatureButton")

        verify(input !== null)
        verify(button !== null)
        verify(!button.enabled)

        testSetup.simulateNormalStatus()

        input.text = "66"
        input.textEdited()

        compare(page.targetTemperatureText, "66")
        verify(button.enabled)
    }

    function test_applyTemperatureButtonDisabledWithoutStatus() {
        const button = findChild(page, "applyTemperatureButton")

        verify(button !== null)
        verify(!appController.statusAvailable)
        verify(!button.enabled)

        compare(testSetup.setTargetTemperatureCount(), 0)
    }

    function test_applyTemperatureButtonDisabledWhenTemperatureUnchanged() {
        testSetup.simulateNormalStatus()

        const input = findChild(page, "targetTemperatureInput")
        const button = findChild(page, "applyTemperatureButton")

        verify(input !== null)
        verify(button !== null)

        input.text = "65"
        input.textEdited()

        compare(page.targetTemperatureText, "65")
        verify(!button.enabled)

        compare(testSetup.setTargetTemperatureCount(), 0)
    }

    function test_temperatureInputValidator() {
        const input = findChild(page, "targetTemperatureInput")
        verify(input !== null)

        // Valid values.
        input.text = "65"
        verify(input.acceptableInput)

        input.text = "65.25"
        verify(input.acceptableInput)

        input.text = "65,25"
        verify(input.acceptableInput)

        input.text = "-20"
        verify(input.acceptableInput)

        input.text = "105"
        verify(input.acceptableInput)

        // Invalid values.
        input.text = ""
        verify(!input.acceptableInput)

        input.text = "abc"
        verify(!input.acceptableInput)

        input.text = "-20.01"
        verify(!input.acceptableInput)

        input.text = "105.01"
        verify(!input.acceptableInput)

        input.text = "105,01"
        verify(!input.acceptableInput)

        input.text = "65.123"
        verify(!input.acceptableInput)
    }

    function test_applyTemperatureButtonDisabledAfterInvalidManualInput() {
        testSetup.simulateNormalStatus()

        const input = findChild(page, "targetTemperatureInput")
        const button = findChild(page, "applyTemperatureButton")

        verify(input !== null)
        verify(button !== null)

        input.text = "66"
        input.textEdited()

        verify(button.enabled)

        input.text = "abc"
        input.textEdited()

        compare(page.targetTemperatureText, "abc")
        verify(!button.enabled)

        compare(testSetup.setTargetTemperatureCount(), 0)
    }

    function test_applyTemperatureButtonEnabledAfterCorrectingInvalidInput() {
        testSetup.simulateNormalStatus()

        const input = findChild(page, "targetTemperatureInput")
        const button = findChild(page, "applyTemperatureButton")

        verify(input !== null)
        verify(button !== null)

        input.text = "abc"
        input.textEdited()

        verify(!button.enabled)

        input.text = "66"
        input.textEdited()

        compare(page.targetTemperatureText, "66")
        verify(button.enabled)
    }

    function test_invalidTemperatureIsNotSentToDevice() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "applyTemperatureButton")
        verify(button !== null)

        page.targetTemperatureText = "abc"

        verify(!button.enabled)

        clickButton(button)

        compare(testSetup.setTargetTemperatureCount(), 0)
    }

    function test_heaterIsNotStartedWhenStatusIsStale() {
        testSetup.setStatusTimeout(100)
        testSetup.simulateHeaterOffStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)

        tryCompare(appController, "statusStale", true, 1000)
        verify(!button.enabled)

        clickButton(button)

        compare(testSetup.startHeaterCount(), 0)
    }

    function test_temperatureCannotBeIncreasedWhenSensorHasError() {
        testSetup.simulateSensorErrorHeaterOffStatus()

        const button = findChild(page, "increaseTemperatureButton")
        verify(button !== null)
        verify(!button.enabled)

        const originalTemperature = page.targetTemperatureText

        clickButton(button)

        compare(page.targetTemperatureText, originalTemperature)
    }

    function test_temperatureCannotBeDecreasedWhenSensorHasError() {
        testSetup.simulateSensorErrorHeaterOffStatus()

        const button = findChild(page, "decreaseTemperatureButton")
        verify(button !== null)
        verify(!button.enabled)

        const originalTemperature = page.targetTemperatureText

        clickButton(button)

        compare(page.targetTemperatureText, originalTemperature)
    }

    function test_heaterCannotBeStartedAgainWhileCommandPending() {
        testSetup.simulateHeaterOffStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)
        verify(button.enabled)

        clickButton(button)

        verify(appController.commandPending)
        verify(!button.enabled)

        clickButton(button)

        compare(testSetup.startHeaterCount(), 1)
    }

    function test_heaterCanBeStoppedAgainAfterStopCommandFailure() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)
        verify(button.enabled)

        clickButton(button)

        verify(appController.commandPending)

        testSetup.simulateCommandFinished(false, "Stop failed")

        tryCompare(appController, "commandPending", false)

        verify(button.enabled)

        clickButton(button)

        compare(testSetup.stopHeaterCount(), 2)
    }

    function test_heaterCanBeStartedAgainAfterStartCommandFailure() {
        testSetup.simulateHeaterOffStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)
        verify(button.enabled)

        clickButton(button)

        verify(appController.commandPending)
        verify(!button.enabled)

        testSetup.simulateCommandFinished(false, "Start failed")

        tryCompare(appController, "commandPending", false)

        verify(button.enabled)
        compare(appController.commandError, "Start failed")
        compare(testSetup.startHeaterCount(), 1)

        clickButton(button)

        verify(appController.commandPending)
        compare(testSetup.startHeaterCount(), 2)
    }

    function test_heaterButtonUpdatesAfterSuccessfulStart() {
        testSetup.simulateHeaterOffStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)
        compare(button.text, "Start heater")

        clickButton(button)

        verify(appController.commandPending)

        testSetup.simulateCommandFinished(true, "")
        tryCompare(appController, "commandPending", false)

        testSetup.simulateNormalStatus()

        tryCompare(appController, "heaterEnabled", true)

        compare(button.text, "Stop heater")
        verify(button.enabled)
    }

    function test_heaterButtonUpdatesAfterSuccessfulStop() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)
        compare(button.text, "Stop heater")

        clickButton(button)

        verify(appController.commandPending)

        testSetup.simulateCommandFinished(true, "")
        tryCompare(appController, "commandPending", false)

        testSetup.simulateHeaterOffStatus()

        tryCompare(appController, "heaterEnabled", false)

        compare(button.text, "Start heater")
        verify(button.enabled)
    }

    function test_heaterButtonRemainsEnabledAfterCommunicationErrorWithValidStatus() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)
        verify(button.enabled)

        testSetup.simulateCommunicationError("Connection lost")

        verify(button.enabled)
    }

    function test_heaterButtonRemainsDisabledAfterTimeoutAndCommunicationError() {
        testSetup.simulateHeaterOffStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)
        verify(button.enabled)

        testSetup.setStatusTimeout(1)
        tryCompare(appController, "statusStale", true)

        testSetup.simulateCommunicationError("Connection lost")

        verify(!button.enabled)
    }

    function test_heaterButtonDisabledWhenTemperatureIsInvalid() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)
        verify(button.enabled)

        testSetup.simulateInvalidTemperatureStatus()

        tryCompare(appController, "temperatureValid", false)

        verify(appController.sensorOk)
        verify(!button.enabled)
    }

    function test_heaterButtonEnabledAfterTemperatureRecovery() {
        testSetup.simulateInvalidTemperatureStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)
        verify(!button.enabled)

        testSetup.simulateNormalStatus()

        tryCompare(appController, "temperatureValid", true)

        verify(button.enabled)
    }

    function test_heaterCanBeStoppedWhenTemperatureIsInvalid() {
        testSetup.simulateInvalidTemperatureHeaterOnStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)

        verify(appController.heaterEnabled)
        verify(appController.sensorOk)
        verify(!appController.temperatureValid)

        compare(button.text, "Stop heater")
        verify(button.enabled)

        clickButton(button)

        compare(testSetup.stopHeaterCount(), 1)
    }

    function test_heaterButtonDisabledWhenTemperatureIsNaN() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)
        verify(button.enabled)

        testSetup.simulateNaNTemperatureStatus()

        tryCompare(appController, "temperatureValid", false)

        verify(appController.sensorOk)
        verify(!button.enabled)

        clickButton(button)

        compare(testSetup.startHeaterCount(), 0)
    }

    function test_heaterButtonDisabledWhenTemperatureIsInfinite() {
        testSetup.simulateNormalStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)
        verify(button.enabled)

        testSetup.simulateInfiniteTemperatureStatus()

        tryCompare(appController, "temperatureValid", false)

        verify(appController.sensorOk)
        verify(!button.enabled)

        clickButton(button)

        compare(testSetup.startHeaterCount(), 0)
    }

    function test_heaterButtonEnabledAtMinimumValidTemperature() {
        testSetup.simulateMinimumValidTemperatureStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)

        verify(appController.sensorOk)
        verify(appController.temperatureValid)
        verify(button.enabled)

        clickButton(button)

        compare(testSetup.startHeaterCount(), 1)
    }

    function test_heaterButtonEnabledAtMaximumValidTemperature() {
        testSetup.simulateMaximumValidTemperatureStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)

        verify(appController.sensorOk)
        verify(appController.temperatureValid)
        verify(button.enabled)

        clickButton(button)

        compare(testSetup.startHeaterCount(), 1)
    }

    function test_heaterCanBeStoppedWhenStatusIsStaleAndCommunicationFails() {
        testSetup.setStatusTimeout(100)
        testSetup.simulateNormalStatus()

        const button = findChild(page, "heaterButton")
        verify(button !== null)

        compare(button.text, "Stop heater")
        verify(button.enabled)

        tryCompare(appController, "statusStale", true, 1000)

        testSetup.simulateCommunicationError("Connection refused")

        compare(appController.errorMessage, "Connection refused")
        verify(appController.statusStale)

        compare(button.text, "Stop heater")
        verify(button.enabled)

        compare(testSetup.stopHeaterCount(), 0)

        clickButton(button)

        compare(testSetup.stopHeaterCount(), 1)
        verify(appController.commandPending)
    }

    function test_temperatureCanBeAppliedAgainAfterCommandFailure() {
        testSetup.simulateNormalStatus()

        const input = findChild(page, "targetTemperatureInput")
        const button = findChild(page, "applyTemperatureButton")
        const errorText = findChild(page, "commandErrorText")

        verify(input !== null)
        verify(button !== null)
        verify(errorText !== null)

        input.text = "72.50"
        input.textEdited()

        compare(page.targetTemperatureText, "72.50")
        verify(button.enabled)

        compare(testSetup.setTargetTemperatureCount(), 0)

        clickButton(button)

        verify(appController.commandPending)
        compare(testSetup.setTargetTemperatureCount(), 1)
        compare(testSetup.lastTargetTemperature(), 72.5)

        testSetup.simulateCommandFinished(
            false,
            "Failed to set temperature"
        )

        tryCompare(appController, "commandPending", false)

        compare(appController.commandError, "Failed to set temperature")
        verify(errorText.visible)
        compare(errorText.text, "Failed to set temperature")

        compare(page.targetTemperatureText, "72.50")
        compare(input.text, "72.50")
        verify(button.enabled)

        clickButton(button)

        verify(appController.commandPending)
        compare(testSetup.setTargetTemperatureCount(), 2)
        compare(testSetup.lastTargetTemperature(), 72.5)
    }

    function test_increaseTemperatureButtonAtUpperLimitBoundary() {
        testSetup.simulateNormalStatus()

        const input = findChild(page, "targetTemperatureInput")
        const button = findChild(page, "increaseTemperatureButton")

        verify(input !== null)
        verify(button !== null)

        input.text = "104.8"
        input.textEdited()

        compare(page.targetTemperatureText, "104.8")
        verify(button.enabled)

        clickButton(button)

        compare(page.targetTemperatureText, "105.00")
        verify(!button.enabled)

        compare(testSetup.setTargetTemperatureCount(), 0)
    }

    function test_decreaseTemperatureButtonAtLowerLimitBoundary() {
        testSetup.simulateNormalStatus()

        const input = findChild(page, "targetTemperatureInput")
        const button = findChild(page, "decreaseTemperatureButton")

        verify(input !== null)
        verify(button !== null)

        input.text = "-19.8"
        input.textEdited()

        compare(page.targetTemperatureText, "-19.8")
        verify(button.enabled)

        clickButton(button)

        compare(page.targetTemperatureText, "-20.00")
        verify(!button.enabled)

        compare(testSetup.setTargetTemperatureCount(), 0)
    }

    function test_temperatureInputAcceptsDecimalPointFromKeyboard() {
        testSetup.simulateNormalStatus()

        const input = findChild(page, "targetTemperatureInput")
        verify(input !== null)
        verify(input.enabled)

        input.forceActiveFocus()
        input.clear()

        keyClick(Qt.Key_6)
        keyClick(Qt.Key_5)
        keyClick(Qt.Key_Period)
        keyClick(Qt.Key_2)
        keyClick(Qt.Key_5)

        compare(input.text, "65.25")
        compare(page.targetTemperatureText, "65.25")
        verify(input.acceptableInput)
    }

    function test_temperatureInputAcceptsDecimalCommaFromKeyboard() {
        testSetup.simulateNormalStatus()

        const input = findChild(page, "targetTemperatureInput")
        verify(input !== null)
        verify(input.enabled)

        input.forceActiveFocus()
        input.clear()

        keyClick(Qt.Key_6)
        keyClick(Qt.Key_5)
        keyClick(Qt.Key_Comma)
        keyClick(Qt.Key_2)
        keyClick(Qt.Key_5)

        compare(input.text, "65,25")
        compare(page.targetTemperatureText, "65,25")
        compare(page.parseTargetTemperature(input.text), 65.25)

        const button = findChild(page, "applyTemperatureButton")
        verify(button !== null)
        verify(button.enabled)

        compare(testSetup.setTargetTemperatureCount(), 0)

        clickButton(button)

        compare(testSetup.setTargetTemperatureCount(), 1)
        compare(testSetup.lastTargetTemperature(), 65.25)
     }

    function test_temperatureAdjustmentButtonsDisabledForInvalidInput() {
        testSetup.simulateNormalStatus()

        const input = findChild(page, "targetTemperatureInput")
        const increaseButton = findChild(page, "increaseTemperatureButton")
        const decreaseButton = findChild(page, "decreaseTemperatureButton")

        verify(input !== null)
        verify(increaseButton !== null)
        verify(decreaseButton !== null)

        const invalidValues = [
            "",
            "abc",
            "-20.01",
            "105.01"
        ]

        for (let i = 0; i < invalidValues.length; ++i) {
            input.text = invalidValues[i]
            input.textEdited()

            compare(page.targetTemperatureText, invalidValues[i])

            verify(
                !increaseButton.enabled,
                "Increase button should be disabled for: " + invalidValues[i]
            )

            verify(
                !decreaseButton.enabled,
                "Decrease button should be disabled for: " + invalidValues[i]
            )
        }
    }
}
