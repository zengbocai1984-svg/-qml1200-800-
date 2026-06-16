from pathlib import Path

DETAIL_PAGES = [
    Path('qml/pages/ATS24DetailPage.qml'),
    Path('qml/pages/ATS26DetailPage.qml'),
    Path('qml/pages/C1C13DetailPage.qml'),
]

for page in DETAIL_PAGES:
    text = page.read_text(encoding='utf-8')
    assert 'property var measuredFlowData' in text, f'{page}: missing measuredFlowData storage'
    assert 'function resetMeasuredFlowData' in text, f'{page}: missing resetMeasuredFlowData()'
    assert 'function appendMeasuredFlowSample' in text, f'{page}: missing appendMeasuredFlowSample()'
    assert '< 0.005' in text, f'{page}: measured curve should keep 10 ms samples'
    assert 'function onFlowChanged(flow)' in text, f'{page}: missing appCore flowChanged handler'
    assert 'drawMeasuredFlowCurve' in text, f'{page}: missing measured curve drawing helper'
    assert 'resetMeasuredFlowData();' in text, f'{page}: start button does not clear measured data'
    assert 'strokeStyle = "#00C853"' in text or "strokeStyle = '#00C853'" in text, f'{page}: measured curve is not green'
    assert 'quadraticCurveTo' in text, f'{page}: measured curve should use smoothed canvas drawing'
    assert 'lineCap = "round"' in text, f'{page}: measured curve line caps should be rounded'
    assert 'Real-time cursor' not in text, f'{page}: vertical realtime cursor should be removed'
    assert 'curX' not in text, f'{page}: vertical realtime cursor drawing still exists'

app_controller_h = Path('Common/AppController.h').read_text(encoding='utf-8')
app_controller_cpp = Path('Common/AppController.cpp').read_text(encoding='utf-8')
assert 'm_currentMeasuredFlow' in app_controller_h, 'AppController: missing realtime flow storage'
assert 'm_measuredFlowTimer' in app_controller_h, 'AppController: missing low-frequency measured flow timer'
assert 'onMeasuredFlowSampleTimeout' in app_controller_h, 'AppController: missing measured flow sampler slot'
assert 'return m_currentMeasuredFlow;' in app_controller_cpp, 'AppController: currentFlow still returns target flow'
assert 'm_currentMeasuredFlow = targetFlow;' in app_controller_cpp, 'AppController: realtime green curve should match the uncorrected set curve'
assert 'm_currentMeasuredFlow = m_currentTargetFlow;' in app_controller_cpp, 'AppController: sampled green curve should reuse the set-curve target flow'
assert 'measuredFlowFromMotorSpeedMilliRpmCommand' not in app_controller_cpp, 'AppController: green curve should not be derived from corrected motor speed'
assert '* m_volumeTravelLinearSlope' not in app_controller_cpp[app_controller_cpp.index('void AppController::onMeasuredFlowSampleTimeout'):app_controller_cpp.index('CurveMotionExtents AppController::calculateCurveMotionExtents')], 'AppController: sampled green curve should not multiply by travel correction'
assert 'm_volumeTravelLinearSlope = readVolumeTravelLinearSlope();' in app_controller_cpp, 'AppController: curve run should reload volume travel calibration before starting'
assert app_controller_cpp.index('emit currentTimeChanged(m_currentTime);', app_controller_cpp.index('void AppController::onSimulationTimeout')) < app_controller_cpp.index('emit flowChanged(m_currentMeasuredFlow);', app_controller_cpp.index('void AppController::onSimulationTimeout')), 'AppController: currentTimeChanged should be emitted before flowChanged so QML samples use the current timestamp'
assert 'isMeasuredFlowActualSpeedSamplingEnabled' in app_controller_cpp, 'AppController: actual-speed sampling switch should remain available'
assert 'DEFAULT_CURVE_SPEED_COMMAND_INTERVAL_MS = 10' in app_controller_cpp, 'AppController: curve speed commands should default to 10 ms'
assert 'sendCurveMotorSpeedCommand' in app_controller_cpp, 'AppController: curve speed commands should use a throttled sender'
assert 'curve_speed_command_interval_ms' in app_controller_cpp, 'AppController: curve speed command interval should be configurable'
assert 'return false;' in app_controller_cpp, 'AppController: actual-speed sampling should default to disabled'
assert 'updateMeasuredFlowFromEncoder' not in app_controller_cpp, 'AppController: control loop still performs extra RS485 encoder reads'
assert 'm_measuredFlowTimer->start' in app_controller_cpp, 'AppController: measured flow sampler is not started'
assert 'm_measuredFlowTimer->stop' in app_controller_cpp, 'AppController: measured flow sampler is not stopped'
assert 'emit flowChanged(m_currentMeasuredFlow)' in app_controller_cpp, 'AppController: measured flow is not emitted to QML'

print('measured flow curve QML checks passed')
