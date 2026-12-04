#pragma once
#include "PluginProcessor.h"
#include <VocalisVisual.h>
#include <VocalisInteraction.h>
class PlaylistEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
 explicit PlaylistEditor(PlaylistProcessor&); ~PlaylistEditor() override;
 void paint(juce::Graphics&) override; void resized() override;
private:
 using SA=juce::AudioProcessorValueTreeState::SliderAttachment;
 using BA=juce::AudioProcessorValueTreeState::ButtonAttachment;
 void timerCallback() override; void writeChoice(int,int); void filePreset(bool);
 struct TargetWheelArea : juce::Component {
  std::function<void(const juce::MouseWheelDetails&)> onWheel;
  void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) override { if (onWheel) onWheel(wheel); }
 };
 struct TargetButton : juce::TextButton {
  std::function<void(const juce::MouseWheelDetails&)> onWheel;
  void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) override { if (onWheel) onWheel(wheel); }
 };
 struct PlaylistLook : vocalis::visual::Look {
  juce::Slider::SliderLayout getSliderLayout(juce::Slider& s) override;
  void drawLinearSlider(juce::Graphics& g,int x,int y,int w,int h,float p,float mn,float mx,juce::Slider::SliderStyle style,juce::Slider& s) override;
  void drawButtonText(juce::Graphics&,juce::TextButton&,bool,bool) override;
 };
 struct OutputMeter : vocalis::visual::Meter {
  explicit OutputMeter(std::atomic<float>& level):Meter(level){}
  void paint(juce::Graphics&) override;
 };
 PlaylistProcessor& p; juce::Component surface; PlaylistLook look;
 juce::Label title,subtitle, thresholdLabel,targetLabel,responseLabel,toneLabel,outputGainLabel,gainLabel,detectorLabel,statusLabel,inputLabel,outputLabel;
 std::array<juce::Label,4> channels; juce::Label activityLabel,clipLabel;
 juce::TextButton prev{"<"},next{">"},load{"LOAD"},save{"SAVE"},bypass{"ACTIVE"},toneOn{"TONE"};
 TargetWheelArea targetWheelArea; vocalis::interaction::WheelSteps targetWheelSteps;
 std::array<TargetButton,3> targets; juce::TextButton responsePrev{"<"},responseNext{">"};
 vocalis::visual::PresetDisplay preset,responseValue;
 vocalis::interaction::NumericSlider up,down,tone,threshold,output;
 std::array<std::unique_ptr<vocalis::visual::Slot>,3> slots;
 std::array<std::atomic<float>,4> levels{};
 std::array<std::unique_ptr<vocalis::visual::Meter>,4> meters;
 vocalis::visual::ValueDisplay gainValue,detectorValue;
 std::vector<std::unique_ptr<SA>> sliders; std::vector<std::unique_ptr<BA>> buttons;
 std::unique_ptr<juce::FileChooser> chooser;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlaylistEditor)
};
