#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

static std::string readFile(const char *path)
{
    std::ifstream file(path);
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

static bool requireContains(const std::string &name, const std::string &content, const std::string &needle)
{
    if (content.find(needle) != std::string::npos) {
        return true;
    }
    std::cerr << name << " missing: " << needle << std::endl;
    return false;
}

static bool requireNotContains(const std::string &name, const std::string &content, const std::string &needle)
{
    if (content.find(needle) == std::string::npos) {
        return true;
    }
    std::cerr << name << " must not contain: " << needle << std::endl;
    return false;
}

int main()
{
    const std::string mainQml = readFile("qml/main.qml");
    const std::string qrc = readFile("qml.qrc");
    const std::string vcPage = readFile("qml/pages/VCPage.qml");

    bool ok = true;
    ok &= requireContains("main.qml", mainQml, "text: \"VC\"");
    ok &= requireContains("main.qml", mainQml, "VCPage");
    ok &= requireContains("qml.qrc", qrc, "qml/pages/VCPage.qml");
    ok &= requireContains("VCPage.qml", vcPage, "VC 肺活量校准");
    ok &= requireContains("VCPage.qml", vcPage, "property double cylinderDiameter: 200.0");
    ok &= requireContains("VCPage.qml", vcPage, "property var vcPoints: [1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0]");
    ok &= requireContains("VCPage.qml", vcPage, "property int vcRepeatCount: 2");
    ok &= requireContains("VCPage.qml", vcPage, "property int currentRepeatIndex: 1");
    ok &= requireContains("VCPage.qml", vcPage, "property bool manualMode: false");
    ok &= requireContains("VCPage.qml", vcPage, "property double manualVolumeLiters");
    ok &= requireContains("VCPage.qml", vcPage, "property double manualFlowLMin");
    ok &= requireContains("VCPage.qml", vcPage, "property bool pendingNextPointRun: false");
    ok &= requireContains("VCPage.qml", vcPage, "volumeCalibrationProgress");
    ok &= requireContains("VCPage.qml", vcPage, "id: volumeProgressBar");
    ok &= requireContains("VCPage.qml", vcPage, "id: vcTablePanel");
    ok &= requireContains("VCPage.qml", vcPage, "id: vcStatusPanel");
    ok &= requireContains("VCPage.qml", vcPage, "Layout.preferredWidth: 510");
    ok &= requireContains("VCPage.qml", vcPage, "运行进度");
    ok &= requireContains("VCPage.qml", vcPage, "columns: 3");
    ok &= requireContains("VCPage.qml", vcPage, "model: page.vcPoints.length * 3");
    ok &= requireContains("VCPage.qml", vcPage, "width: 162");
    ok &= requireContains("VCPage.qml", vcPage, "height: 39");
    ok &= requireContains("VCPage.qml", vcPage, "function activeVolume()");
    ok &= requireContains("VCPage.qml", vcPage, "function activeSpeedRpm()");
    ok &= requireContains("VCPage.qml", vcPage, "function speedRpmFromFlowLMin(flowLMin)");
    ok &= requireContains("VCPage.qml", vcPage, "function selectedPointIndex()");
    ok &= requireContains("VCPage.qml", vcPage, "function nextPointIndex()");
    ok &= requireContains("VCPage.qml", vcPage, "function resetRepeatIndex()");
    ok &= requireContains("VCPage.qml", vcPage, "function advanceRepeatOrSelectNextPoint()");
    ok &= requireContains("VCPage.qml", vcPage, "function selectNextPointAndRun()");
    ok &= requireContains("VCPage.qml", vcPage, "function runSelectedVolumeAfterReset()");
    ok &= requireContains("VCPage.qml", vcPage, "id: nextPointRunDelay");
    ok &= requireContains("VCPage.qml", vcPage, "onCurveStartResetInProgressChanged");
    ok &= requireContains("VCPage.qml", vcPage, "text: pendingNextPointRun ? \"复位中\" : \"下一点\"");
    ok &= requireContains("VCPage.qml", vcPage, "NumericKeypadPopup");
    ok &= requireContains("VCPage.qml", vcPage, "最大允许误差");
    ok &= requireContains("VCPage.qml", vcPage, "\"次数\"");
    ok &= requireContains("VCPage.qml", vcPage, "page.vcRepeatCount + \"次\"");
    ok &= requireContains("VCPage.qml", vcPage, "page.currentRepeatIndex + \"/\" + page.vcRepeatCount");
    ok &= requireContains("VCPage.qml", vcPage, "\"下一点按当前次数设置，依次执行全部 VC 测量点。\"");
    ok &= requireContains("VCPage.qml", vcPage, "Math.max(volume * 0.03, 0.050)");
    ok &= requireContains("VCPage.qml", vcPage, "appCore.runCalibrationVolume(page.activeVolume(), page.cylinderDiameter, page.activeSpeedRpm())");
    ok &= requireContains("VCPage.qml", vcPage, "appCore.requestCalibration(page.activeSpeedRpm())");
    ok &= requireContains("VCPage.qml", vcPage, "page.selectNextPointAndRun()");
    ok &= requireContains("VCPage.qml", vcPage, "volumeResetPromptDialog");
    ok &= requireNotContains("VCPage.qml", vcPage, "\"选择\"");
    ok &= requireNotContains("VCPage.qml", vcPage, "\"已选\"");
    ok &= requireNotContains("VCPage.qml", vcPage, "\"测量要求\"");
    ok &= requireNotContains("VCPage.qml", vcPage, "\"匀速排出，记录实际值\"");
    ok &= requireNotContains("VCPage.qml", vcPage, "缸径");
    ok &= requireNotContains("VCPage.qml", vcPage, "修正系数");
    ok &= requireNotContains("VCPage.qml", vcPage, "活塞行程");
    ok &= requireNotContains("VCPage.qml", vcPage, "丝杆");
    ok &= requireNotContains("VCPage.qml", vcPage, "电机圈数");
    ok &= requireNotContains("VCPage.qml", vcPage, "编码器");
    return ok ? 0 : 1;
}
