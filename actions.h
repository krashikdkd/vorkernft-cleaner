#pragma once
namespace cleaner {
enum Action : int { Full=101, Quick, Update, History, Cleanup };
enum class Outcome { ScanComplete, Updated, NeedsReview, Failed };
constexpr const wchar_t* arguments(int action) {
    switch (action) {
        case Full: return L"-Scan -ScanType 2";
        case Quick: return L"-Scan -ScanType 1";
        case Update: return L"-SignatureUpdate";
        default: return nullptr;
    }
}
constexpr Outcome classify(int action, unsigned long code) {
    if (action == Update) return code == 0 ? Outcome::Updated : Outcome::Failed;
    if (action != Quick && action != Full) return Outcome::Failed;
    return code == 0 ? Outcome::ScanComplete :
           code == 2 ? Outcome::NeedsReview : Outcome::Failed;
}
}
