#include "search/Ranker.h"

float Ranker::calculateScore(const TokenOccurrence& occ, 
                             const std::string& queryToken, 
                             const std::string& indexToken,
                             uint8_t filterRole) const {
    float score = 0.0f;

    // 1. Term frequency component (more occurrences = higher relevance)
    score += occ.frequency * 1.0f;

    // 2. Exact case-sensitive match bonus (since the index maps case-insensitively)
    if (queryToken == indexToken) {
        score += 10.0f;
    }

    // 3. Role-based matching bonuses
    if (filterRole != 0) {
        // Target search (e.g., class search, function search, variable search)
        if (occ.roles & filterRole) {
            score += 100.0f; // Massive boost for matching user's explicit intent
        }
    } else {
        // General keyword search: reward definitions over general usage
        if (occ.roles & ROLE_CLASS) {
            score += 15.0f;
        }
        if (occ.roles & ROLE_FUNCTION) {
            score += 10.0f;
        }
        if (occ.roles & ROLE_VARIABLE) {
            score += 5.0f;
        }
    }

    return score;
}
