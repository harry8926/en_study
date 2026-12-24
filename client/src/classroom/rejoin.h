#pragma once
#include <string>
#include <stdexcept>
#include "room_names.h"

namespace classroom {
// All requests target the original assignment. A lost HTTP response may mean
// the server already committed the operation, so read its state before replay.
template<class Client>
picojson::value rejoin(const Client& api, const std::wstring& path, int pendingIndex,
                       const std::string& answer, bool startRequested, bool finishRequested) {
    picojson::value info=api.enter(path);
    const std::string stage=info.get("stage").get<std::string>();
    if(stage==TEST_STAGE_SUBMITTED) return info;
    if(stage==TEST_STAGE_RECEIVED) return startRequested?api.stage(path,TEST_STAGE_STARTED):info;
    if(stage==TEST_STAGE_ENDED || stage==TEST_STAGE_EVALUATING || (stage==TEST_STAGE_STARTED && finishRequested))
        return api.finish(path,stage);
    if(stage!=TEST_STAGE_STARTED) throw std::runtime_error("Unexpected test state. Check with your teacher.");
    if(pendingIndex>=0) {
        double saved=info.get("answered").get<double>();
        if(saved==pendingIndex) return api.answer(path,pendingIndex,answer);
        if(saved<pendingIndex) throw std::runtime_error("Answer history changed. Check with your teacher.");
    }
    return info;
}
}
