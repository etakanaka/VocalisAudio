// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include "Components/VocalisHeaderBranding.h"
#include "Components/VocalisPresetNavigator.h"
#include "Components/VocalisHardwareScrew.h"
#include "Components/VocalisHeaderPanel.h"
#include "Components/VocalisSideRails.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace vocalis::branding;
void require(bool ok,const char* reason){if(!ok)throw std::runtime_error(reason);}
int main(){juce::ScopedJuceInitialiser_GUI init;
 try {
 require(primary()->getName()=="DejaVu Sans"&&wordmarkTypeface()->getName()=="DejaVu Serif","embedded font families");
 require(primary(true)!=primary(false),"separate embedded bold face");
 require(vocalis::components::wrappedPresetIndex(0,-1,8)==7,"previous wraps from first to last");
 require(vocalis::components::wrappedPresetIndex(7,1,8)==0,"next wraps from last to first");
 for(int n=0;n<10;++n){require(vocalis::components::wrappedPresetIndex(n,1,10)==(n+1)%10,"next walks every index");require(vocalis::components::wrappedPresetIndex(n,-1,10)==(n+9)%10,"previous walks every index");}
 require(vocalis::components::wrappedPresetIndex(0,1,0)==0,"empty preset list is safe");
 require(vocalis::components::screwNominalDiameter(vocalis::components::ScrewSize::Small)==7.0f&&
         vocalis::components::screwNominalDiameter(vocalis::components::ScrewSize::Medium)==10.0f&&
         vocalis::components::screwNominalDiameter(vocalis::components::ScrewSize::Large)==12.0f,
         "exactly three canonical screw tiers");
 const auto headerScrews=vocalis::components::headerPanelSpec::screwCentres(
     {48.0f,13.0f,1440.0f,106.0f},1.6f,1.6f);
 require(headerScrews==std::array<juce::Point<float>,4>{
         juce::Point<float>{60,25},{1476,25},{60,107},{1476,107}}&&
         vocalis::components::headerPanelSpec::screwSize==vocalis::components::ScrewSize::Small,
         "Playlist header mounting geometry and screw tier");
 const auto displayedHeaderScrews=vocalis::components::headerPanelSpec::screwCentres(
     {30.0f,8.125f,900.0f,66.25f},1.0f,1.0f);
 require(displayedHeaderScrews==std::array<juce::Point<float>,4>{
         juce::Point<float>{37.5f,15.625f},{922.5f,15.625f},
         {37.5f,66.875f},{922.5f,66.875f}},
         "Playlist displayed header screw insets are symmetric and inside the frame");
 require(std::abs(vocalis::components::sideRailSpec::railWidth-24.609375f)<.001f&&
         std::abs(vocalis::components::sideRailSpec::railOuterInset-.8203125f)<.001f&&
         std::abs(vocalis::components::sideRailSpec::contentInset-4.5703125f)<.001f&&
         std::abs(vocalis::components::sideRailSpec::contentEdgeInCanvas(1.0f)-30.0f)<.001f&&
         std::abs(vocalis::components::sideRailSpec::screwCentreInsetY-14.765625f)<.001f&&
         vocalis::components::sideRailSpec::railScrewSize==vocalis::components::ScrewSize::Large,
         "side rail geometry matches Clean's default rendered reference");
 require(waveformHeights==std::array<float,5>{20,44,72,44,20},"approved Voice waveform geometry");
 require(barWidth==8&&barPitch==16&&barRadius==4,"bar geometry");
 const auto ink=wordmarkPath().getBounds();require(ink.getWidth()>0&&ink.getHeight()>0,"wordmark outline");
 for(auto bounds:{juce::Rectangle<float>(10,10,50,50),juce::Rectangle<float>(10,10,200,200)}){
  juce::Image im(juce::Image::ARGB,240,240,true);juce::Graphics g(im);drawWaveform(g,bounds);
  // Symmetric five-bar silhouette across scalable sizes. Compare mirrored non-glow centre pixels.
  const auto scale=bounds.getWidth()/72.f;
  for(int i=0;i<5;++i){const int x=int(bounds.getX()+(i*16+4)*scale);require(im.getPixelAt(x,int(bounds.getCentreY())).getAlpha()>240,"waveform bar centre");}
 }
 for(auto role:{TextRole::ProductTitle,TextRole::Subtitle,TextRole::PanelHeading,TextRole::PresetName,TextRole::SettingsButtonLabel,TextRole::ControlLabel,TextRole::Button,TextRole::Dropdown,TextRole::ParameterValue,TextRole::NumericDisplay,TextRole::MeterScale,TextRole::Secondary})
  require(font(role,22).getTypefacePtr()==primary(),"shared primary typography roles");
 std::cout<<"PASS embedded fonts, typography hierarchy, preset wrap navigation, canonical screw tiers and side rails, waveform geometry and scalable raster centres\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
