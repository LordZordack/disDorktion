#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "DisDorktionFaceplateData.h"
#include "plugin/ControlHelpState.h"
#include "plugin/FaceplateDrawing.h"
#include "plugin/PluginEditor.h"
#include "plugin/PluginProcessor.h"

namespace
{
class ControlledPresetDialogs final : public disdorktion::PresetDialogs
{
public:
    juce::PopupMenu menu;
    std::function<void(int)> menuDone;
    std::function<void(juce::File)> fileDone;
    std::function<void(bool)> overwriteDone;
    juce::String error;
    juce::File suggested;
    bool saving = false;
    void showMenu(juce::PopupMenu value, juce::Component&, std::function<void(int)> done) override
    { menu = std::move(value); menuDone = std::move(done); }
    void chooseFile(bool save, const juce::File& path, std::function<void(juce::File)> done) override
    { saving = save; suggested = path; fileDone = std::move(done); }
    void showError(const juce::String& value) override { error = value; }
    void confirmOverwrite(const juce::File&, std::function<void(bool)> done) override
    { overwriteDone = std::move(done); }
    int findAction(const juce::String& label) const
    {
        for (juce::PopupMenu::MenuItemIterator it(menu, true); it.next();)
            if (it.getItem().text == label) return it.getItem().itemID;
        return 0;
    }
    bool enabled(const juce::String& label) const
    {
        for (juce::PopupMenu::MenuItemIterator it(menu, true); it.next();)
            if (it.getItem().text == label) return it.getItem().isEnabled;
        return false;
    }
    void select(const juce::String& label)
    {
        const auto id = findAction(label);
        REQUIRE(id != 0);
        auto done = std::move(menuDone);
        REQUIRE(static_cast<bool>(done));
        done(id);
    }
};

juce::Component* findControl(juce::Component& root, const juce::String& id)
{
    if (root.getComponentID() == id) return &root;
    for (auto* child : root.getChildren())
        if (auto* found = findControl(*child, id)) return found;
    return nullptr;
}

void requireVisibleControls(disdorktion::PluginEditor& editor)
{
    std::vector<juce::Rectangle<int>> occupied;
    const auto requireControl = [&](const char* id)
    {
        auto* control = findControl(editor, id);
        REQUIRE(control != nullptr);
        REQUIRE(control->isVisible());
        const auto bounds = editor.getLocalArea(control, control->getLocalBounds());
        REQUIRE(bounds.getWidth() >= 40);
        REQUIRE(bounds.getHeight() >= 20);
        REQUIRE(editor.getLocalBounds().contains(bounds));
        for (const auto& other : occupied) REQUIRE_FALSE(bounds.intersects(other));
        occupied.push_back(bounds);
        if (const auto* knob = dynamic_cast<juce::Slider*>(control))
            REQUIRE(knob->getSliderStyle() == juce::Slider::RotaryHorizontalVerticalDrag);
    };
    for (const auto& parameter : disdorktion::fullChainControls) requireControl(parameter.id);
}
}

TEST_CASE("Production editor exposes all host controls at minimum and expanded sizes", "[adapter][editor]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor;
    {
        disdorktion::PluginEditor editor(processor);
        REQUIRE(editor.getWidth() <= 1040);
        REQUIRE(editor.getHeight() <= 948);
        for (const auto size : {juce::Point<int>(624, 569), juce::Point<int>(780, 711), juce::Point<int>(1040, 948), juce::Point<int>(1300, 1185), juce::Point<int>(1000, 1000), juce::Point<int>(1300, 680)})
        {
            editor.setSize(size.x, size.y);
            requireVisibleControls(editor);
            const auto snapshotDirectory = juce::SystemStats::getEnvironmentVariable("DISDORKTION_EDITOR_SNAPSHOT_DIR", {});
            if (snapshotDirectory.isNotEmpty())
            {
                const auto target = juce::File(snapshotDirectory).getChildFile("v009-editor-" + juce::String(size.x) + "x" + juce::String(size.y) + ".png");
                auto stream = target.createOutputStream();
                REQUIRE(stream != nullptr);
                REQUIRE(stream->setPosition(0));
                REQUIRE(stream->truncate().wasOk());
                juce::PNGImageFormat png;
                REQUIRE(png.writeImageToStream(editor.createComponentSnapshot(editor.getLocalBounds()), *stream));
            }
        }
        REQUIRE(findControl(editor, "presetMenu") != nullptr);
        REQUIRE(findControl(editor, "initialize") == nullptr);
        REQUIRE(findControl(editor, "clearOverloads") == nullptr);
    }
    disdorktion::PluginEditor reopened(processor);
    requireVisibleControls(reopened);
}

TEST_CASE("v009 control placement comes from the artwork geometry", "[adapter][editor][v009]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor;
    disdorktion::PluginEditor editor(processor);
    editor.setSize(1040, 948);

    auto* capture = dynamic_cast<disdorktion::faceplate::RotarySlider*>(findControl(editor, "captureRateHz"));
    auto* lowPass = findControl(editor, "lpResponse");
    auto* highPass = findControl(editor, "hpResponse");
    REQUIRE(capture);
    REQUIRE(lowPass);
    REQUIRE(highPass);
    const auto captureBounds = editor.getLocalArea(capture, capture->getLocalBounds());
    REQUIRE(editor.getLocalPoint(capture, capture->knobBounds().getCentre()).x == Catch::Approx(76.96f));
    REQUIRE(captureBounds.contains(77, 358));
    REQUIRE(captureBounds.contains(77, 420));
    REQUIRE(editor.getLocalPoint(lowPass, juce::Point<int>()).y
        < editor.getLocalPoint(highPass, juce::Point<int>()).y);

    editor.setSize(1200, 948);
    REQUIRE(editor.getLocalPoint(capture, capture->knobBounds().getCentre()).x == Catch::Approx(156.96f));
}

TEST_CASE("v009 embedded assets reject malformed placement data", "[adapter][editor][v009]")
{
    using disdorktion::FaceplateLayout;
    using namespace DisDorktionFaceplateData;
    const auto json = juce::String::fromUTF8(layout_json, layout_jsonSize);
    const auto layout = FaceplateLayout::parse(json);
    REQUIRE(layout);
    REQUIRE(layout->controls.front().pivot.x == Catch::Approx(76.96f));
    REQUIRE(std::string_view(layout->controls[20].parameter) == "lpResponse");
    REQUIRE(std::string_view(layout->controls[23].parameter) == "hpResponse");
    REQUIRE_FALSE(FaceplateLayout::parse("{}"));
    REQUIRE_FALSE(FaceplateLayout::parse(json.replace("receiver_r1c2", "receiver_r1c1")));
    REQUIRE_FALSE(FaceplateLayout::parse(json.replace("76.96", "-76.96")));
    REQUIRE_FALSE(FaceplateLayout::parse(json.replace("\"nameWindow\"", "\"otherWindow\"")));

    const auto& assets = disdorktion::FaceplateAssets::embedded();
    REQUIRE(assets.layout);
    REQUIRE(assets.plate.getWidth() == 4160);
    REQUIRE(assets.knobs.back().getWidth() == 384);
    REQUIRE(disdorktion::faceplate::presetMask('D') != 0);
    REQUIRE(disdorktion::faceplate::presetMask('7') == 0x07);
    REQUIRE(disdorktion::faceplate::presetMask(' ') == 0);
    REQUIRE(disdorktion::faceplate::presetMask(0x2605) == 0x40);
}

TEST_CASE("Faceplate layout rejects missing control-name hover geometry", "[adapter][editor][help]")
{
    using namespace DisDorktionFaceplateData;
    const auto json = juce::String::fromUTF8(layout_json, layout_jsonSize);
    REQUIRE(disdorktion::FaceplateLayout::parse(json));
    REQUIRE_FALSE(disdorktion::FaceplateLayout::parse(json.replace("\"labelBounds\"", "\"missingLabelBounds\"")));
}

TEST_CASE("Control help requires a fresh delay after leaving or changing names", "[adapter][editor][help]")
{
    const juce::String capture{"Capture rate"}, bitDepth{"Bit depth"};
    disdorktion::ControlHelpState hover;

    CHECK(hover.update(&capture, 0.0) == nullptr);
    CHECK(hover.update(&capture, 1499.0) == nullptr);
    CHECK(hover.update(nullptr, 1499.0) == nullptr);
    CHECK(hover.update(&capture, 1500.0) == nullptr);
    CHECK(hover.update(&capture, 3000.0) == &capture);
    CHECK(hover.update(&bitDepth, 3001.0) == nullptr);
    CHECK(hover.update(&bitDepth, 4500.0) == nullptr);
    CHECK(hover.update(&bitDepth, 4501.0) == &bitDepth);
    hover.reset();
    CHECK(hover.update(&bitDepth, 4502.0) == nullptr);
    CHECK(hover.update(nullptr, 7000.0) == nullptr);
}

TEST_CASE("Control help follows the printed names through faceplate scaling", "[adapter][editor][help]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor;
    disdorktion::PluginEditor editor(processor);
    const auto& layout = disdorktion::FaceplateAssets::embedded().layout;
    REQUIRE(layout);
    auto* canvas = findControl(editor, "faceplate");
    REQUIRE(canvas);

    for (const auto size : {juce::Point<int>{624, 569}, {1300, 1185}, {1200, 948}})
    {
        editor.setSize(size.x, size.y);
        const auto helpAt = [&](juce::Point<float> point)
        {
            return layout->helpAt(canvas->getLocalPoint(&editor, editor.getLocalPoint(canvas, point)));
        };

        disdorktion::ControlHelpState hover;
        for (const auto& control : layout->controls)
        {
            CAPTURE(control.parameter, size.x, size.y);
            const auto* parameter = processor.parameterState().getParameter(control.parameter);
            REQUIRE(parameter);
            const auto value = parameter->getValue();
            const auto* help = helpAt(control.labelBounds.getCentre());
            REQUIRE(help == &control.help);
            CHECK(help->isNotEmpty());
            CHECK(hover.update(help, 0.0) == nullptr);
            CHECK(hover.update(help, 1500.0) == help);
            CHECK(helpAt(control.pivot) == nullptr);
            CHECK(helpAt(control.value.bounds.getCentre()) == nullptr);
            CHECK(hover.update(helpAt(control.value.bounds.getCentre()), 1501.0) == nullptr);
            CHECK(parameter->getValue() == value);
        }
        CHECK(helpAt({350.0f, 450.0f}) == nullptr);
        CHECK(helpAt(layout->preset.bounds.getCentre()) != nullptr);
    }

    const auto checkCaption = [&](juce::Point<float> point, const char* expected)
    {
        const auto* help = layout->helpAt(point);
        REQUIRE(help);
        CHECK(help->containsIgnoreCase(expected));
    };
    checkCaption({893.0f, 318.0f}, "frequency");
    checkCaption({863.0f, 468.0f}, "dispersion");
    checkCaption({962.0f, 616.0f}, "low-pass");
    checkCaption({962.0f, 775.0f}, "high-pass");
}

TEST_CASE("v009 cutoff readout hit opens the attached slider value editor", "[adapter][editor][v009]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor;
    disdorktion::PluginEditor editor(processor);
    editor.setSize(1040, 948);
    editor.setVisible(true);
    auto* cutoff = dynamic_cast<disdorktion::faceplate::RotarySlider*>(findControl(editor, "hpCutoffHz"));
    REQUIRE(cutoff);
    REQUIRE(cutoff->valueToProportionOfLength(std::sqrt(20.0 * 20000.0)) == Catch::Approx(0.5));
    const auto readoutPoint = editor.getLocalPoint(cutoff, cutoff->valueBounds().getCentre());
    auto* readout = dynamic_cast<juce::Label*>(editor.getComponentAt(readoutPoint));
    REQUIRE(readout);
    REQUIRE(readout->isEditableOnSingleClick());
    readout->showEditor();
    REQUIRE(readout->getCurrentTextEditor());
    readout->getCurrentTextEditor()->setText("500 Hz");
    readout->hideEditor(false);
    REQUIRE(cutoff->getValue() == Catch::Approx(500.0));
    REQUIRE(processor.parameterState().getRawParameterValue("hpCutoffHz")->load() == Catch::Approx(500.0));
    readout->showEditor();
    REQUIRE(readout->getCurrentTextEditor());
    readout->getCurrentTextEditor()->setText("1000 Hz");
    readout->hideEditor(true);
    REQUIRE(cutoff->getValue() == Catch::Approx(500.0));
}

TEST_CASE("v009 dBFS readouts clear their own overload latch", "[adapter][editor][v009]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor;
    processor.prepareToPlay(48000, 512);
    disdorktion::PluginEditor editor(processor);
    editor.setSize(1040, 948);
    editor.setVisible(true);
    auto* input = dynamic_cast<juce::Button*>(editor.getComponentAt(juce::Point<int>{625, 658}));
    auto* output = dynamic_cast<juce::Button*>(editor.getComponentAt(juce::Point<int>{625, 715}));
    REQUIRE(input);
    REQUIRE(output);
    REQUIRE(input != output);
    REQUIRE_FALSE(input->isEnabled());
    REQUIRE_FALSE(output->isEnabled());

    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer midi;
    for (int block = 0; block < 3; ++block)
    {
        for (int channel = 0; channel < audio.getNumChannels(); ++channel)
            juce::FloatVectorOperations::fill(audio.getWritePointer(channel), 2.0f, audio.getNumSamples());
        processor.processBlockBypassed(audio, midi);
    }
    const auto deadline = juce::Time::getMillisecondCounter() + 2000;
    while ((!input->isEnabled() || !output->isEnabled()) && juce::Time::getMillisecondCounter() < deadline)
    {
        juce::Thread::sleep(5);
        juce::Timer::callPendingTimersSynchronously();
    }
    REQUIRE(input->isEnabled());
    REQUIRE(output->isEnabled());
    REQUIRE(input->getWantsKeyboardFocus());
    REQUIRE(output->getWantsKeyboardFocus());
    REQUIRE(input->onClick);
    REQUIRE(output->onClick);

    juce::AudioBuffer<float> empty(2, 0);
    input->onClick();
    processor.processBlock(empty, midi);
    const auto afterInput = processor.readMeters();
    REQUIRE_FALSE(afterInput.inputOverload);
    REQUIRE(afterInput.outputOverload);
    output->onClick();
    processor.processBlock(empty, midi);
    REQUIRE_FALSE(processor.readMeters().outputOverload);
}

TEST_CASE("Editor attachments synchronize sliders choices buttons and active restore", "[adapter][editor]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor;
    disdorktion::PluginEditor editor(processor);
    auto& state = processor.parameterState();
    auto* gain = dynamic_cast<juce::Slider*>(findControl(editor, "inputGainDb"));
    auto* depth = dynamic_cast<juce::Slider*>(findControl(editor, "bitDepth"));
    auto* response = dynamic_cast<juce::Slider*>(findControl(editor, "hpResponse"));
    REQUIRE(gain != nullptr); REQUIRE(depth != nullptr); REQUIRE(response != nullptr);
    gain->setValue(6.0, juce::sendNotificationSync);
    REQUIRE(state.getRawParameterValue("inputGainDb")->load() == Catch::Approx(6.0f));
    depth->setValue(2, juce::sendNotificationSync);
    REQUIRE(state.getRawParameterValue("bitDepth")->load() == 2.0f);
    response->setValue(1, juce::sendNotificationSync);
    REQUIRE(state.getRawParameterValue("hpResponse")->load() == 1.0f);

    juce::MemoryBlock saved;
    processor.getStateInformation(saved);
    auto* gainParameter = state.getParameter("inputGainDb");
    gainParameter->setValueNotifyingHost(gainParameter->convertTo0to1(-12.0f));
    REQUIRE(gain->getValue() == Catch::Approx(-12.0f));
    processor.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
    REQUIRE(gain->getValue() == Catch::Approx(6.0f));
    REQUIRE(depth->getValue() == 2);

    disdorktion::PluginProcessor independent;
    disdorktion::PluginEditor independentEditor(independent);
    auto* independentGain = dynamic_cast<juce::Slider*>(findControl(independentEditor, "inputGainDb"));
    REQUIRE(independentGain != nullptr);
    REQUIRE(independentGain->getValue() == 0.0);
    gain->setValue(9.0, juce::sendNotificationSync);
    REQUIRE(independentGain->getValue() == 0.0);
}

TEST_CASE("Editor numeric entry preserves readable Hz dB and percent units", "[adapter][editor]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor;
    disdorktion::PluginEditor editor(processor);
    struct Entry { const char* id; const char* typed; double expected; const char* suffix; };
    const Entry entries[] {
        {"hpCutoffHz", "1234 Hz", 1234.0, "Hz"},
        {"tanhDriveDb", "6.5 dB", 6.5, "dB"},
        {"globalMix", "37.5 %", 0.375, "%"},
        {"shape", "-25 %", -0.25, "%"},
        {"combDelayMs", "12.5 ms", 12.5, "ms"},
        {"combFeedforward", "-0.75", -0.75, "-0.75"},
        {"combFeedback", "0.9", 0.9, "0.90"},
        {"toneDb", "-4.5 dB", -4.5, "dB"}
    };
    for (const auto& entry : entries)
    {
        CAPTURE(entry.id);
        auto* slider = dynamic_cast<juce::Slider*>(findControl(editor, entry.id));
        REQUIRE(slider != nullptr);
        REQUIRE(slider->getValueFromText(entry.typed) == Catch::Approx(entry.expected));
        REQUIRE(slider->getTextFromValue(entry.expected).contains(entry.suffix));
        slider->setValue(slider->getValueFromText(entry.typed), juce::sendNotificationSync);
        REQUIRE(processor.parameterState().getRawParameterValue(entry.id)->load() == Catch::Approx(entry.expected));
    }
}

TEST_CASE("Deferred preset menu selection survives refresh before and after edits", "[adapter][editor][presets][issue43-regression]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor;
    auto dialogs = std::make_shared<ControlledPresetDialogs>();
    {
        disdorktion::PluginEditor editor(processor, dialogs);
        auto* presets = dynamic_cast<juce::TextButton*>(findControl(editor, "presetMenu"));
        auto* gain = dynamic_cast<juce::Slider*>(findControl(editor, "inputGainDb"));
        REQUIRE(presets != nullptr); REQUIRE(gain != nullptr);
        presets->onClick();
        REQUIRE_FALSE(dialogs->enabled("Delete preset"));
        // This ordering reproduced the previous ComboBox bug before replacement.
        juce::Thread::sleep(80);
        juce::Timer::callPendingTimersSynchronously();
        dialogs->select("Folded");
        REQUIRE(processor.matchingFactoryPreset() == 3);
        REQUIRE(presets->getButtonText() == "Folded");
        gain->setValue(6.0, juce::sendNotificationSync);
        REQUIRE(processor.matchingFactoryPreset() == -1);
        presets->onClick();
        juce::Thread::sleep(80);
        juce::Timer::callPendingTimersSynchronously();
        dialogs->select("Reset to defaults");
        REQUIRE(processor.matchingFactoryPreset() == 0);
        REQUIRE(processor.parameterState().getRawParameterValue("tanhDriveDb")->load() == 0.0f);
        REQUIRE(processor.parameterState().getRawParameterValue("folderDriveDb")->load() == 0.0f);
        REQUIRE(gain->getValue() == Catch::Approx(0.0));
        gain->setValue(9.0, juce::sendNotificationSync);
    }
    {
        disdorktion::PluginEditor reopened(processor, dialogs);
        auto* presets = dynamic_cast<juce::TextButton*>(findControl(reopened, "presetMenu"));
        REQUIRE(presets != nullptr);
        REQUIRE(presets->getButtonText().contains("*"));
        presets->onClick();
        dialogs->select("Subtle Warmth");
        REQUIRE(processor.matchingFactoryPreset() == 1);
    }
    disdorktion::PluginEditor reopened(processor, dialogs);
    auto* presets = dynamic_cast<juce::TextButton*>(findControl(reopened, "presetMenu"));
    REQUIRE(presets != nullptr);
    REQUIRE(presets->getButtonText() == "Subtle Warmth");
}

TEST_CASE("Preset dialogs cancel stale operations and retain user identity across editor reopen", "[adapter][editor][presets][issue43]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor;
    auto dialogs = std::make_shared<ControlledPresetDialogs>();
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("disdorktion-editor-" + juce::Uuid().toString());
    struct Cleanup { juce::File file; ~Cleanup() { file.deleteRecursively(); } } cleanup {folder};
    const auto file = folder.getChildFile("My sound.disdorktionpreset");
    {
        disdorktion::PluginEditor editor(processor, dialogs);
        auto* button = dynamic_cast<juce::TextButton*>(findControl(editor, "presetMenu"));
        REQUIRE(button != nullptr);
        button->onClick();
        juce::StringArray labels;
        for (juce::PopupMenu::MenuItemIterator it(dialogs->menu); it.next();)
            if (!it.getItem().isSeparator) labels.add(it.getItem().text);
        REQUIRE(labels.joinIntoString("|").startsWith("Save preset|Save preset as|Load preset|Delete preset|Reset to defaults|Factory presets|User presets"));
        dialogs->select("Save preset as");
        REQUIRE(dialogs->saving);
        REQUIRE(dialogs->suggested.getParentDirectory() == processor.defaultUserPresetDirectory());
        auto cancelled = std::move(dialogs->fileDone);
        cancelled({});
        REQUIRE(processor.getPresetInfo().type == disdorktion::PresetType::factory);

        button->onClick(); dialogs->select("Save preset as");
        auto save = std::move(dialogs->fileDone); save(file);
        REQUIRE(file.existsAsFile());
        REQUIRE(processor.getPresetInfo().type == disdorktion::PresetType::user);
        button->onClick();
        REQUIRE(dialogs->enabled("Delete preset"));
        dialogs->select("Save preset as");
        juce::MemoryBlock restore;
        disdorktion::PluginProcessor other;
        REQUIRE(other.loadFactoryPreset(2));
        other.getStateInformation(restore);
        processor.setStateInformation(restore.getData(), static_cast<int>(restore.getSize()));
        auto stale = std::move(dialogs->fileDone);
        const auto staleFile = folder.getChildFile("stale.disdorktionpreset");
        stale(staleFile);
        REQUIRE_FALSE(staleFile.exists());
        REQUIRE(processor.matchingFactoryPreset() == 2);

        button->onClick(); dialogs->select("Load preset");
        REQUIRE_FALSE(dialogs->saving);
        auto load = std::move(dialogs->fileDone); load(file);
        REQUIRE(processor.getPresetInfo().file == file);
        button->onClick(); dialogs->select("Load preset");
        auto failedLoad = std::move(dialogs->fileDone); failedLoad(folder.getChildFile("missing.disdorktionpreset"));
        REQUIRE(dialogs->error.isNotEmpty());
        REQUIRE(processor.getPresetInfo().file == file);
    }
    {
        disdorktion::PluginEditor editor(processor, dialogs);
        auto* button = dynamic_cast<juce::TextButton*>(findControl(editor, "presetMenu"));
        REQUIRE(button->getButtonText() == "My sound");
        button->onClick(); dialogs->select("Delete preset");
        REQUIRE_FALSE(file.exists());
        REQUIRE(processor.matchingFactoryPreset() == 0);
        button->onClick();
        auto pendingMenu = std::move(dialogs->menuDone);
        REQUIRE(processor.loadFactoryPreset(2));
        pendingMenu(dialogs->findAction("Folded"));
        REQUIRE(processor.matchingFactoryPreset() == 2);
        button->onClick(); dialogs->select("Save preset as");
    }
    // A native completion may arrive after the editor has closed.
    auto afterClose = std::move(dialogs->fileDone);
    REQUIRE(static_cast<bool>(afterClose));
    afterClose(file);
    REQUIRE_FALSE(file.exists());
}

TEST_CASE("Save as confirms the normalized extension target before replacing it", "[adapter][editor][presets][issue43-overwrite]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor;
    auto dialogs = std::make_shared<ControlledPresetDialogs>();
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("disdorktion-overwrite-" + juce::Uuid().toString());
    struct Cleanup { juce::File file; ~Cleanup() { file.deleteRecursively(); } } cleanup {folder};
    const auto file = folder.getChildFile("Existing.disdorktionpreset");
    REQUIRE(processor.savePresetAs(file).wasOk());
    const auto original = file.loadFileAsString();
    REQUIRE(processor.loadFactoryPreset(2));
    disdorktion::PluginEditor editor(processor, dialogs);
    auto* button = dynamic_cast<juce::TextButton*>(findControl(editor, "presetMenu"));
    button->onClick(); dialogs->select("Save preset as");
    auto choose = std::move(dialogs->fileDone); choose(folder.getChildFile("Existing"));
    REQUIRE(static_cast<bool>(dialogs->overwriteDone));
    REQUIRE(file.loadFileAsString() == original);
    auto cancel = std::move(dialogs->overwriteDone); cancel(false);
    REQUIRE(file.loadFileAsString() == original);
    button->onClick(); dialogs->select("Save preset as");
    choose = std::move(dialogs->fileDone); choose(folder.getChildFile("Existing"));
    auto confirm = std::move(dialogs->overwriteDone); confirm(true);
    REQUIRE(file.loadFileAsString() != original);
    REQUIRE(processor.getPresetInfo().file == file);
}

TEST_CASE("Overwrite confirmation cannot save after restore or editor closure", "[adapter][editor][presets][issue43-overwrite]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor;
    auto dialogs = std::make_shared<ControlledPresetDialogs>();
    const auto file = juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("disdorktion-confirm-" + juce::Uuid().toString() + ".disdorktionpreset");
    struct Cleanup { juce::File file; ~Cleanup() { file.deleteFile(); } } cleanup {file};
    REQUIRE(processor.savePresetAs(file).wasOk());
    const auto original = file.loadFileAsString();
    auto editor = std::make_unique<disdorktion::PluginEditor>(processor, dialogs);
    auto* button = dynamic_cast<juce::TextButton*>(findControl(*editor, "presetMenu"));
    button->onClick(); dialogs->select("Save preset as");
    auto choose = std::move(dialogs->fileDone); choose(file);
    REQUIRE(static_cast<bool>(dialogs->overwriteDone));
    juce::MemoryBlock restored;
    disdorktion::PluginProcessor other;
    REQUIRE(other.loadFactoryPreset(2)); other.getStateInformation(restored);
    processor.setStateInformation(restored.getData(), static_cast<int>(restored.getSize()));
    auto stale = std::move(dialogs->overwriteDone); stale(true);
    REQUIRE(file.loadFileAsString() == original);
    REQUIRE(processor.getPresetInfo().factoryIndex == 2);
    button->onClick(); dialogs->select("Save preset as");
    choose = std::move(dialogs->fileDone); choose(file);
    auto afterClose = std::move(dialogs->overwriteDone);
    REQUIRE(static_cast<bool>(afterClose));
    editor.reset(); afterClose(true);
    REQUIRE(file.loadFileAsString() == original);
}

TEST_CASE("Editor has no mute bypass or damping enable and displays Off endpoints", "[adapter][editor][issue38]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor; disdorktion::PluginEditor editor(processor);
    for(const auto* id : {"inputMute","outputMute","inputBypass","chainBypass","referenceGain","referenceBypass","combDampingEnabled"})
        REQUIRE(findControl(editor,id)==nullptr);
    for(const auto* id : {"tanhDriveDb","folderDriveDb","hpCutoffHz","lpCutoffHz"})
    {
        auto* slider=dynamic_cast<juce::Slider*>(findControl(editor,id)); REQUIRE(slider);
        const auto off=juce::String(id)=="lpCutoffHz" ? slider->getMaximum() : slider->getMinimum();
        REQUIRE(slider->getTextFromValue(off)=="Off");
        REQUIRE(slider->getValueFromText("Off")==off);
    }
    for(const auto* id : {"captureRateHz","hpCutoffHz","lpCutoffHz"})
    {
        auto* slider=dynamic_cast<juce::Slider*>(findControl(editor,id)); REQUIRE(slider);
        const auto lo=slider->getMinimum(), hi=slider->getMaximum();
        for(const double fraction : {0.25,0.5,0.75})
            REQUIRE(slider->proportionOfLengthToValue(fraction)==Catch::Approx(lo*std::pow(hi/lo,fraction)).epsilon(2e-6));
        REQUIRE(slider->getValueFromText("1234 Hz")==1234.0);
    }
    const auto input=editor.getLocalArea(findControl(editor,"inputGainDb"),findControl(editor,"inputGainDb")->getLocalBounds());
    const auto driver=editor.getLocalArea(findControl(editor,"driver"),findControl(editor,"driver")->getLocalBounds());
    REQUIRE(input.getY()>driver.getY()); REQUIRE(input.getX()<driver.getX());
}

TEST_CASE("Editor Waveshaper controls follow processing order and new controls accept numeric entry", "[adapter][editor][issue38]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor; disdorktion::PluginEditor editor(processor);
    juce::Rectangle<int> previous;
    for(const auto* id : {"tanhDriveDb","folderDriveDb","folderThreshold","waveshaperTrimDb","waveshaperMix"})
    {
        auto* control=findControl(editor,id); REQUIRE(control);
        const auto bounds=editor.getLocalArea(control,control->getLocalBounds());
        if(!previous.isEmpty()) REQUIRE((bounds.getY()>previous.getY() || (bounds.getY()==previous.getY() && bounds.getX()>previous.getX())));
        previous=bounds;
    }
    struct Entry {const char* id; const char* text; double value;};
    for(const auto& entry : {Entry{"driver","2.5 x",2.5},Entry{"waveshaperTrimDb","-3 dB",-3},Entry{"waveshaperMix","25 %",0.25}})
    {
        auto* slider=dynamic_cast<juce::Slider*>(findControl(editor,entry.id)); REQUIRE(slider);
        REQUIRE(slider->getValueFromText(entry.text)==entry.value);
        slider->setValue(slider->getValueFromText(entry.text),juce::sendNotificationSync);
        REQUIRE(processor.parameterState().getRawParameterValue(entry.id)->load()==Catch::Approx(entry.value));
    }
}

TEST_CASE("Editor three column geometry and stepped choices", "[adapter][editor][issue42]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor; disdorktion::PluginEditor editor(processor);
    const std::vector<std::vector<const char*>> groups {
        {"captureRateHz","crush","bitDepth","shape","jitter","crusherMix"},
        {"tanhDriveDb","folderDriveDb","folderThreshold","driver","waveshaperTrimDb","waveshaperMix"},
        {"combDelayMs","dispersionFrequencyHz","combDampingHz","combFeedforward","dispersionMix","toneDb","combFeedback","lpCutoffHz","lpResponse","combMix","hpCutoffHz","hpResponse"},
        {"inputGainDb","globalMix","outputGainDb"}};
    for (const auto size : {juce::Point<int>(624,569),juce::Point<int>(780,711),juce::Point<int>(1040,948),juce::Point<int>(1300,1185),juce::Point<int>(1000,1000),juce::Point<int>(1300,680)})
    {
        editor.setSize(size.x,size.y);
        for (const auto& group : groups)
        {
            std::vector<juce::Rectangle<int>> bounds;
            for (const auto* id : group)
            {
                auto* c=findControl(editor,id); REQUIRE(c);
                bounds.push_back(editor.getLocalArea(c,c->getLocalBounds())); const auto i=bounds.size()-1;
                if(i%3) { REQUIRE(std::abs(bounds[i].getY()-bounds[i-1].getY()) <= 2); REQUIRE(bounds[i].getX()>bounds[i-1].getRight()); }
                if(i>=3) { REQUIRE(std::abs(bounds[i].getX()-bounds[i-3].getX()) <= 2); REQUIRE(bounds[i].getY()>bounds[i-3].getBottom()); }
            }
        }
        for(const auto* id : {"inputWaveform","outputWaveform","presetMenu","inputMeter","outputMeter"})
        {
            auto* c=findControl(editor,id); REQUIRE(c); REQUIRE(c->isVisible());
            REQUIRE(editor.getLocalBounds().contains(editor.getLocalArea(c,c->getLocalBounds())));
        }
    }
    for(const auto* id : {"bitDepth","hpResponse","lpResponse"})
    {
        auto* slider=dynamic_cast<juce::Slider*>(findControl(editor,id)); REQUIRE(slider);
        auto* parameter=processor.parameterState().getParameter(id);
        const juce::StringArray names=juce::String(id)=="bitDepth" ? juce::StringArray{"1","2","3","4","5","6","7","8","16","32","64"} : juce::StringArray{"Butterworth","Chebyshev I","Chebyshev II"};
        REQUIRE(slider->getInterval()==1.0);
        for(int i=0;i<names.size();++i)
        {
            CAPTURE(id,i); REQUIRE(slider->getTextFromValue(i)==names[i]); REQUIRE(slider->getValueFromText(names[i])==i);
            slider->setValue(i,juce::sendNotificationSync); REQUIRE(processor.parameterState().getRawParameterValue(id)->load()==i);
            parameter->setValueNotifyingHost(parameter->convertTo0to1(static_cast<float>(names.size()-1-i))); REQUIRE(slider->getValue()==names.size()-1-i);
        }
        slider->setValue(1,juce::sendNotificationSync); juce::MemoryBlock saved; processor.getStateInformation(saved);
        slider->setValue(0,juce::sendNotificationSync); processor.setStateInformation(saved.getData(),static_cast<int>(saved.getSize())); REQUIRE(slider->getValue()==1);
        REQUIRE(slider->getDoubleClickReturnValue()==parameter->convertFrom0to1(parameter->getDefaultValue()));
    }
}

TEST_CASE("Editor corner resize preserves aspect ratio from sixty to one hundred twenty five percent", "[adapter][editor][issue42][scaling]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor; disdorktion::PluginEditor editor(processor);
    auto* limits = editor.getConstrainer();
    REQUIRE(limits);
    REQUIRE(limits->getMinimumWidth() == 624);
    REQUIRE(limits->getMinimumHeight() == 569);
    REQUIRE(limits->getMaximumWidth() == 1300);
    REQUIRE(limits->getMaximumHeight() == 1185);
    REQUIRE(limits->getFixedAspectRatio() == Catch::Approx(1040.0 / 948.0));
    for (const auto requested : {juce::Rectangle<int>(0,0,100,100), juce::Rectangle<int>(0,0,900,700), juce::Rectangle<int>(0,0,2000,2000)})
    {
        auto bounds = requested;
        limits->checkBounds(bounds, editor.getBounds(), {-10000,-10000,20000,20000}, false,false,true,true);
        REQUIRE(bounds.getWidth() >= 624); REQUIRE(bounds.getHeight() >= 569);
        REQUIRE(bounds.getWidth() <= 1300); REQUIRE(bounds.getHeight() <= 1185);
        REQUIRE(std::abs(bounds.getWidth() - bounds.getHeight() * 1040.0 / 948.0) <= 1.0);
    }
}

TEST_CASE("Editor uniformly scales every content descendant and preserves interaction and parameter values", "[adapter][editor][issue42][scaling]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor; disdorktion::PluginEditor editor(processor);
    editor.setVisible(true);
    editor.setSize(1040, 948);
    auto* gain = dynamic_cast<juce::Slider*>(findControl(editor,"inputGainDb")); REQUIRE(gain);
    gain->setValue(6.0, juce::sendNotificationSync);
    struct Geometry { juce::Component* component; juce::Point<float> origin, corner; float fontHeight; };
    std::vector<Geometry> baseline;
    const auto collect = [&](const auto& self, juce::Component& parent) -> void
    {
        for (auto* child : parent.getChildren())
        {
            if (!child->isVisible() || dynamic_cast<juce::ResizableCornerComponent*>(child)) continue;
            const auto* label = dynamic_cast<juce::Label*>(child);
            baseline.push_back({child, editor.getLocalPoint(child,juce::Point<float>()),
                editor.getLocalPoint(child,juce::Point<float>(static_cast<float>(child->getWidth()),static_cast<float>(child->getHeight()))),
                label ? label->getFont().getHeight() : 0.0f});
            self(self,*child);
        }
    };
    collect(collect,editor);
    REQUIRE(baseline.size() >= 81);
    for (const auto size : {juce::Point<int>(624,569),juce::Point<int>(780,711),juce::Point<int>(1040,948),juce::Point<int>(1300,1185),juce::Point<int>(1000,1000),juce::Point<int>(1300,680)})
    {
        CAPTURE(size.x,size.y);
        editor.setSize(size.x,size.y);
        const auto scale = juce::jmin(size.x/1040.0f,size.y/948.0f);
        const auto offsetX = (size.x - 1040 * scale) * 0.5f;
        const auto offsetY = (size.y - 948 * scale) * 0.5f;
        for (const auto& expected : baseline)
        {
            const auto* child = expected.component;
            CAPTURE(child->getComponentID(),child->getTitle());
            const auto origin = editor.getLocalPoint(child,juce::Point<float>());
            const auto corner = editor.getLocalPoint(child,juce::Point<float>(static_cast<float>(child->getWidth()),static_cast<float>(child->getHeight())));
            REQUIRE(origin.x == Catch::Approx(expected.origin.x*scale + offsetX).margin(0.001));
            REQUIRE(origin.y == Catch::Approx(expected.origin.y*scale + offsetY).margin(0.001));
            REQUIRE(corner.x == Catch::Approx(expected.corner.x*scale + offsetX).margin(0.001));
            REQUIRE(corner.y == Catch::Approx(expected.corner.y*scale + offsetY).margin(0.001));
            if (const auto* label = dynamic_cast<const juce::Label*>(child))
                REQUIRE(label->getFont().getHeight() == Catch::Approx(expected.fontHeight));
        }
        for (const auto& control : disdorktion::fullChainControls)
        {
            auto* slider = dynamic_cast<juce::Slider*>(findControl(editor,control.id)); REQUIRE(slider);
            auto* hit = editor.getComponentAt(editor.getLocalPoint(slider,slider->getLocalBounds().getCentre()));
            REQUIRE((hit == slider || slider->isParentOf(hit)));
        }
        REQUIRE(gain->getValue() == Catch::Approx(6.0));
        REQUIRE(processor.parameterState().getRawParameterValue("inputGainDb")->load() == Catch::Approx(6.0));
    }
    editor.setScaleFactor(1.5f);
    editor.setSize(780,711);
    REQUIRE(editor.getTransform() == juce::AffineTransform::scale(1.5f));
    for (const auto& expected : baseline)
    {
        const auto origin = editor.getLocalPoint(expected.component,juce::Point<float>());
        REQUIRE(origin.x == Catch::Approx(expected.origin.x*0.75f).margin(0.001));
        REQUIRE(origin.y == Catch::Approx(expected.origin.y*0.75f).margin(0.001));
    }
    auto* hit = editor.getComponentAt(editor.getLocalPoint(gain,gain->getLocalBounds().getCentre()));
    REQUIRE((hit == gain || gain->isParentOf(hit)));
    gain->setValue(9.0,juce::sendNotificationSync);
    REQUIRE(processor.parameterState().getRawParameterValue("inputGainDb")->load() == Catch::Approx(9.0));
}

TEST_CASE("The presets popup changes randomization strength and locks without changing the sound", "[adapter][editor][issue44]")
{
    juce::ScopedJuceInitialiser_GUI library;
    disdorktion::PluginProcessor processor;
    auto dialogs = std::make_shared<ControlledPresetDialogs>();
    juce::PopupMenu retainedMenu;
    juce::Slider* retainedAmount = nullptr;
    {
        disdorktion::PluginEditor editor(processor, dialogs);
        auto* presets = dynamic_cast<juce::TextButton*>(findControl(editor, "presetMenu"));
        auto* dice = dynamic_cast<juce::Button*>(findControl(editor, "randomizePreset"));
        auto* gain = dynamic_cast<disdorktion::faceplate::RotarySlider*>(findControl(editor, "driver"));
        REQUIRE(presets);
        REQUIRE(dice);
        REQUIRE(gain);
        presets->onClick();
        juce::Slider* amount = nullptr;
        for (juce::PopupMenu::MenuItemIterator it(dialogs->menu); it.next();)
            if (auto* row = it.getItem().customComponent.get())
                amount = dynamic_cast<juce::Slider*>(findControl(*row, "randomizationAmount"));
        REQUIRE(amount);
        retainedMenu = dialogs->menu;
        retainedAmount = amount;
        auto& value = *processor.parameterState().getParameter("driver");
        const auto before = value.getValue();
        amount->setValue(100, juce::sendNotificationSync);
        REQUIRE(value.getValue() == before);
        dialogs->select("Lock randomizable parameters");
        REQUIRE_FALSE(gain->isEnabled());
        dice->onClick();
        REQUIRE(value.getValue() == before);
        auto* row = gain->getParentComponent();
        const auto readout = gain->valueBounds().getCentre();
        REQUIRE(row->getComponentAt(readout) == row);
        auto source = juce::Desktop::getInstance().getMainMouseSource();
        const auto now = juce::Time::getCurrentTime();
        const auto rightClick = [&](juce::Point<float> position)
        {
            auto* target = row->getComponentAt(position);
            REQUIRE(target);
            const auto local = target->getLocalPoint(row, position);
            row->mouseDown(juce::MouseEvent(source, local, juce::ModifierKeys::rightButtonModifier,
                                           0, 0, 0, 0, 0, target, target, now, local, now, 1, false));
            REQUIRE_FALSE(dialogs->menuDone);
            REQUIRE(value.getValue() == before);
        };
        rightClick(readout);
        REQUIRE(gain->isEnabled());
        REQUIRE_FALSE(processor.isParameterLocked("driver"));
        REQUIRE_FALSE(processor.isParameterLocked("outputGainDb"));
        rightClick(gain->knobBounds().getCentre());
        REQUIRE_FALSE(gain->isEnabled());
        REQUIRE(processor.isParameterLocked("driver"));
        rightClick(gain->knobBounds().getCentre());
        REQUIRE(gain->isEnabled());
        rightClick(readout);
        REQUIRE_FALSE(gain->isEnabled());
        presets->onClick();
        dialogs->select("Lock randomizable parameters");
    }
    retainedAmount->setValue(25, juce::sendNotificationSync);
    disdorktion::PluginEditor reopened(processor, dialogs);
    auto* presets = dynamic_cast<juce::TextButton*>(findControl(reopened, "presetMenu"));
    auto* gain = findControl(reopened, "driver");
    REQUIRE(presets);
    REQUIRE(gain);
    REQUIRE_FALSE(gain->isEnabled());
    REQUIRE(processor.getRandomizationAmount() == 1.0f);
    presets->onClick();
    dialogs->select("Unlock randomizable parameters");
    REQUIRE(gain->isEnabled());
}

TEST_CASE("The editor opens compact and global controls stay editable", "[adapter][editor][issue56]")
{
    juce::ScopedJuceInitialiser_GUI library;
    disdorktion::PluginProcessor processor;
    disdorktion::PluginEditor editor(processor);
    CHECK(editor.getWidth() <= 832);
    CHECK(editor.getHeight() <= 758);
    CHECK(editor.isResizable());

    processor.setAllParametersLocked(true);
    disdorktion::PluginEditor reopened(processor);
    for (const auto* id : {"inputGainDb", "globalMix", "outputGainDb"})
    {
        CAPTURE(id);
        auto* slider = dynamic_cast<disdorktion::faceplate::RotarySlider*>(findControl(reopened, id));
        REQUIRE(slider);
        CHECK(slider->isEnabled());
        auto* row = slider->getParentComponent();
        const auto point = slider->knobBounds().getCentre();
        const auto now = juce::Time::getCurrentTime();
        row->mouseDown(juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),
                                        point, juce::ModifierKeys::rightButtonModifier,
                                        0, 0, 0, 0, 0, row, row, now, point, now, 1, false));
        CHECK(slider->isEnabled());
        CHECK_FALSE(processor.isParameterLocked(id));
    }
}

TEST_CASE("The die shows a different face on every roll", "[adapter][editor][issue44]")
{
    juce::ScopedJuceInitialiser_GUI library;
    disdorktion::PluginProcessor processor;
    disdorktion::PluginEditor editor(processor);
    editor.setSize(disdorktion::FaceplateLayout::width, disdorktion::FaceplateLayout::height);
    auto* button = dynamic_cast<juce::Button*>(findControl(editor, "randomizePreset"));
    REQUIRE(button);
    const auto& die = disdorktion::FaceplateAssets::embedded().layout->die.bounds;
    const auto offset = 0.22f * juce::jmin(die.getWidth(), die.getHeight());
    const auto readFace = [&]
    {
        const auto image = editor.createComponentSnapshot(die.getSmallestIntegerContainer());
        const auto centre = die.getCentre() - die.getSmallestIntegerContainer().getPosition().toFloat();
        unsigned mask = 0;
        for (int row = -1; row <= 1; ++row)
            for (int column = -1; column <= 1; ++column)
            {
                const auto pip = (centre + juce::Point<float>(column * offset, row * offset)).roundToInt();
                if (image.getPixelAt(pip.x, pip.y) == disdorktion::faceplate::phosphor)
                    mask |= 1u << ((row + 1) * 3 + column + 1);
            }
        return mask;
    };
    constexpr std::array<unsigned, 6> faces{0x010, 0x101, 0x111, 0x145, 0x155, 0x16d};
    auto previous = readFace();
    REQUIRE(previous == faces[4]);
    for (const auto lockAll : {false, true})
    {
        processor.setAllParametersLocked(lockAll);
        processor.setRandomizationAmount(lockAll ? 1.0f : 0.0f);
        for (int roll = 0; roll < 6; ++roll)
        {
            button->onClick();
            const auto face = readFace();
            CHECK(std::find(faces.begin(), faces.end(), face) != faces.end());
            CHECK(face != previous);
            previous = face;
        }
    }
}

TEST_CASE("v009 preset window exposes the full name and an accessible menu action", "[adapter][editor][v009]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor;
    auto dialogs = std::make_shared<ControlledPresetDialogs>();
    disdorktion::PluginEditor editor(processor, dialogs);
    editor.setSize(1040, 948);
    editor.setVisible(true);
    auto* preset = dynamic_cast<juce::TextButton*>(findControl(editor, "presetMenu"));
    REQUIRE(preset);
    REQUIRE(preset->getTitle().contains(processor.getPresetInfo().name));
    REQUIRE(editor.getComponentAt(juce::Point<int>{150, 873}) == preset);
    editor.setVisible(false);
    editor.addToDesktop(0);
    const auto* accessibility = preset->getAccessibilityHandler();
    REQUIRE(accessibility);
    REQUIRE(accessibility->getTitle().contains(processor.getPresetInfo().name));
    REQUIRE(accessibility->getActions().contains(juce::AccessibilityActionType::press));
    REQUIRE(accessibility->getActions().invoke(juce::AccessibilityActionType::press));
}

TEST_CASE("Editor waveform history clears on gaps lifecycle and reopen", "[adapter][editor][issue42]")
{
    juce::ScopedJuceInitialiser_GUI gui;
    disdorktion::PluginProcessor processor;
    processor.prepareToPlay(48000, 512);
    auto editor=std::make_unique<disdorktion::PluginEditor>(processor);
    const auto description=[&](const char* id) { return findControl(*editor,id)->getDescription(); };
    // The timer thread advances countdowns independently of synchronous dispatch.
    // Wait for the observable state rather than assuming a sleep made it due.
    const auto waitFor=[&](const auto& ready)
    {
        const auto deadline=juce::Time::getMillisecondCounter()+2000;
        while(!ready() && juce::Time::getMillisecondCounter()<deadline)
        {
            juce::Thread::sleep(5);
            juce::Timer::callPendingTimersSynchronously();
        }
        INFO("Input: " << description("inputWaveform") << "; output: " << description("outputWaveform"));
        REQUIRE(ready());
    };
    juce::AudioBuffer<float> audio(2,512); juce::MidiBuffer midi;
    for(int block=0;block<40;++block)
    {
        for(int n=0;n<audio.getNumSamples();++n)
        {
            const auto sample=0.85f*std::sin(static_cast<float>(block*512+n)*0.017f);
            audio.setSample(0,n,sample); audio.setSample(1,n,-0.5f*sample);
        }
        processor.processBlock(audio,midi);
    }
    waitFor([&] { return !description("inputWaveform").contains(": 0 frames")
                        && !description("outputWaveform").contains(": 0 frames"); });
    REQUIRE_FALSE(description("inputWaveform").contains(": 0 frames"));
    REQUIRE_FALSE(description("outputWaveform").contains(": 0 frames"));
    const auto snapshotDirectory=juce::SystemStats::getEnvironmentVariable("DISDORKTION_EDITOR_SNAPSHOT_DIR",{});
    if(snapshotDirectory.isNotEmpty())
    {
        auto stream=juce::File(snapshotDirectory).getChildFile("v009-editor-waveform.png").createOutputStream();
        REQUIRE(stream); REQUIRE(stream->setPosition(0)); REQUIRE(stream->truncate().wasOk());
        juce::PNGImageFormat png; REQUIRE(png.writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()),*stream));
        editor->setSize(624,569);
        for(const auto* id : {"hpResponse","lpResponse"})
            dynamic_cast<juce::Slider*>(findControl(*editor,id))->setValue(2,juce::sendNotificationSync);
        auto longest=juce::File(snapshotDirectory).getChildFile("v009-editor-long-response.png").createOutputStream();
        REQUIRE(longest); REQUIRE(longest->setPosition(0)); REQUIRE(longest->truncate().wasOk());
        REQUIRE(png.writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds()),*longest));
    }
    waitFor([&] { return description("inputWaveform").contains(": 0 frames")
                        && description("outputWaveform").contains(": 0 frames"); });
    audio.clear();
    processor.processBlock(audio, midi);
    waitFor([&] { return !description("inputWaveform").contains(": 0 frames")
                        && !description("outputWaveform").contains(": 0 frames"); });
    // Overflow publishes an initial contiguous window; the next publication has
    // a sequence gap and must discard all history preceding that gap.
    auto& history=processor.getInputWaveformHistory();
    std::array<float,48> samples {}; const float* channels[] {samples.data()};
    for(int i=0;i<600;++i) history.push(channels,1,48);
    waitFor([&] { return description("inputWaveform").contains(": 512 frames"); });
    history.push(channels,1,48);
    waitFor([&] { return description("inputWaveform").contains(": 1 frames"); });
    INFO("After overflow and next publication: " << description("inputWaveform"));
    REQUIRE(description("inputWaveform").contains(": 1 frames"));
    processor.releaseResources();
    waitFor([&] { return description("inputWaveform").contains(": 0 frames")
                        && description("outputWaveform").contains(": 0 frames"); });
    REQUIRE(description("inputWaveform").contains(": 0 frames"));
    REQUIRE(description("outputWaveform").contains(": 0 frames"));
    processor.prepareToPlay(48000,512); history.push(channels,1,48);
    editor.reset(); editor=std::make_unique<disdorktion::PluginEditor>(processor);
    waitFor([&] { return description("inputWaveform").contains(": 0 frames"); });
    REQUIRE(description("inputWaveform").contains(": 0 frames"));
}
