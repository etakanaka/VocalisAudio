// Copyright (C) 2026 Enos Takanaka. AGPL-3.0-or-later.
#pragma once
#include <juce_core/juce_core.h>
namespace vocalis {
inline juce::File normaliseCsvExportPath(juce::File file) {
 if (file == juce::File()) return {};
 auto name = file.getFileName();
 while (name.endsWithIgnoreCase(".csv.csv")) name = name.dropLastCharacters(4);
 if (!name.endsWithIgnoreCase(".csv")) name += ".csv";
 return file.getSiblingFile(name);
}
}
