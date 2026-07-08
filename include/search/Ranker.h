#ifndef RANKER_H
#define RANKER_H

#include "parser/CodeParser.h"
#include <string>

class Ranker {
public:
    virtual ~Ranker() = default;

    // Calculates a relevance score for a single token occurrence in a document.
    // Supports dynamic query intent via filterRole and exact case matching.
    virtual float calculateScore(const TokenOccurrence& occ, 
                                 const std::string& queryToken, 
                                 const std::string& indexToken,
                                 uint8_t filterRole = 0) const;
};

#endif // RANKER_H
