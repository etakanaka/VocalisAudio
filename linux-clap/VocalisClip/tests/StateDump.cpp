#include <juce_data_structures/juce_data_structures.h>
#include <iostream>
int main(int argc,char** argv){if(argc!=2)return 2;juce::MemoryBlock b;if(!juce::File(argv[1]).loadFileAsData(b))return 3;auto v=juce::ValueTree::readFromData(b.getData(),b.getSize());if(!v.isValid())return 4;std::cout<<v.toXmlString();}
