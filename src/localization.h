// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

class QCoreApplication;

namespace Localization {

// Picks the UI language and installs the matching translator.
// English is used when the system language is English, otherwise Czech (the default language).
// When Czech is used, the default locale is also set to Czech so numbers are formatted accordingly (4,7 %).
void install(QCoreApplication &app);

} // namespace Localization
