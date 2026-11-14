// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma Singleton

import QtQuick

// Formatting of numbers for display and for the input fields, in the language of the application
QtObject {
    // 4.7 -> "4,7" (Czech) / "4.7" (English), 500 -> "500". At most maxDecimals decimals, no needless zeros,
    // no digit grouping. Empty text for null / undefined.
    function number(value, maxDecimals) {
        if (value === null || value === undefined)
            return ""
        let text = Number(value).toFixed(maxDecimals)
        if (text.indexOf(".") >= 0)
            text = text.replace(/0+$/, "").replace(/\.$/, "")
        return text.replace(".", Qt.locale().decimalPoint)
    }

    // "500 ml · 4,7 %", for food (no volume and alcohol) an empty text
    function details(volumeMl, alcohol) {
        const parts = []
        if (volumeMl !== null && volumeMl !== undefined)
            parts.push(qsTr("%1 ml").arg(number(volumeMl, 0)))
        if (alcohol !== null && alcohol !== undefined)
            parts.push(qsTr("%1%").arg(number(alcohol, 1)))
        return parts.join(" · ")
    }
}
