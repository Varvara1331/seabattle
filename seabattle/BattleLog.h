#pragma once
#include <string>
#include <vector>

class BattleLog 
{
    public:
        void add(const std::string& line) { entries_.push_back(line); }
        void clear() { entries_.clear(); }

        const std::vector<std::string>& entries() const { return entries_; }

    private:
        std::vector<std::string> entries_;
};