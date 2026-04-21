#pragma once
#include <queue>
#include <string>
#include <unordered_set>
#include <vector>

namespace Grammar {
class NFA;
NFA MakeStar(const char &character);
NFA MakePlus(const char &character);
NFA MakeQuestion(const char &character);
NFA Concatenate(const NFA &nfa1, const NFA &nfa2);
NFA Union(const NFA &nfa1, const NFA &nfa2);
NFA MakeSimple(const char &character);

enum class TransitionType { Epsilon, a, b };
struct Transition {
  TransitionType type;
  int to;
  Transition(TransitionType type, int to) : type(type), to(to) {}
};

class NFA {
private:
  int start;
  std::unordered_set<int> ends;
  std::vector<std::vector<Transition>> transitions;

public:
  NFA() = default;
  ~NFA() = default;

  std::unordered_set<int>
  GetEpsilonClosure(std::unordered_set<int> states) const {
    std::unordered_set<int> closure;
    std::queue<int> queue;
    for (const auto &state : states) {
      if (closure.find(state) != closure.end())
        continue;
      queue.push(state);
      closure.insert(state);
    }
    while (!queue.empty()) {
      int current = queue.front();
      queue.pop();
      if (current < transitions.size()) {
        for (const auto &transition : transitions[current]) {
          if (transition.type == TransitionType::Epsilon) {
            if (closure.find(transition.to) == closure.end()) {
              queue.push(transition.to);
              closure.insert(transition.to);
            }
          }
        }
      }
    }
    return closure;
  }

  std::unordered_set<int> Advance(std::unordered_set<int> current_states,
                                  char character) const {
    std::unordered_set<int> closure = GetEpsilonClosure(current_states);
    std::unordered_set<int> next_states;
    TransitionType target_type = (character == 'a' ? TransitionType::a : TransitionType::b);
    
    for (int state : closure) {
      if (state < transitions.size()) {
        for (const auto &transition : transitions[state]) {
          if (transition.type == target_type) {
            next_states.insert(transition.to);
          }
        }
      }
    }
    return GetEpsilonClosure(next_states);
  }

  bool IsAccepted(int state) const { return ends.find(state) != ends.end(); }

  int GetStart() const { return start; }

  friend NFA MakeStar(const char &character);
  friend NFA MakePlus(const char &character);
  friend NFA MakeQuestion(const char &character);
  friend NFA MakeSimple(const char &character);
  friend NFA Concatenate(const NFA &nfa1, const NFA &nfa2);
  friend NFA Union(const NFA &nfa1, const NFA &nfa2);
};

class RegexChecker {
private:
  NFA nfa;

public:
  bool Check(const std::string &str) const {
    std::unordered_set<int> current_states;
    current_states.insert(nfa.GetStart());
    current_states = nfa.GetEpsilonClosure(current_states);
    for (char c : str) {
      current_states = nfa.Advance(current_states, c);
      if (current_states.empty()) return false;
    }
    for (int state : current_states) {
      if (nfa.IsAccepted(state)) return true;
    }
    return false;
  }

  RegexChecker(const std::string &regex) {
    // Split by '|'
    std::vector<std::string> parts;
    std::string current_part;
    for (char c : regex) {
      if (c == '|') {
        parts.push_back(current_part);
        current_part = "";
      } else {
        current_part += c;
      }
    }
    parts.push_back(current_part);

    std::vector<NFA> part_nfas;
    for (const auto& part : parts) {
      if (part.empty()) continue;
      NFA part_nfa;
      bool first = true;
      for (size_t i = 0; i < part.length(); ++i) {
        char c = part[i];
        char op = 0;
        if (i + 1 < part.length() && (part[i+1] == '*' || part[i+1] == '+' || part[i+1] == '?')) {
          op = part[i+1];
          i++;
        }
        
        NFA atom;
        if (op == '*') atom = MakeStar(c);
        else if (op == '+') atom = MakePlus(c);
        else if (op == '?') atom = MakeQuestion(c);
        else atom = MakeSimple(c);

        if (first) {
          part_nfa = atom;
          first = false;
        } else {
          part_nfa = Concatenate(part_nfa, atom);
        }
      }
      part_nfas.push_back(part_nfa);
    }

    if (part_nfas.empty()) {
        // Should not happen based on problem description
    } else {
      nfa = part_nfas[0];
      for (size_t i = 1; i < part_nfas.size(); ++i) {
        nfa = Union(nfa, part_nfas[i]);
      }
    }
  }
};

NFA MakeStar(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.insert(0);
  nfa.transitions.push_back(std::vector<Transition>());
  if (character == 'a') {
    nfa.transitions[0].push_back({TransitionType::a, 0});
  } else {
    nfa.transitions[0].push_back({TransitionType::b, 0});
  }
  return nfa;
}

NFA MakePlus(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.insert(1);
  nfa.transitions.resize(2);
  TransitionType type = (character == 'a' ? TransitionType::a : TransitionType::b);
  nfa.transitions[0].push_back({type, 1});
  nfa.transitions[1].push_back({type, 1});
  return nfa;
}

NFA MakeQuestion(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.insert(0);
  nfa.ends.insert(1);
  nfa.transitions.resize(2);
  TransitionType type = (character == 'a' ? TransitionType::a : TransitionType::b);
  nfa.transitions[0].push_back({type, 1});
  return nfa;
}

NFA Concatenate(const NFA &nfa1, const NFA &nfa2) {
  NFA res;
  res.start = nfa1.start;
  res.transitions = nfa1.transitions;
  int offset = res.transitions.size();
  
  for (const auto& trans_list : nfa2.transitions) {
    std::vector<Transition> new_trans_list;
    for (const auto& t : trans_list) {
      new_trans_list.push_back({t.type, t.to + offset});
    }
    res.transitions.push_back(new_trans_list);
  }
  
  for (int end_state : nfa1.ends) {
    res.transitions[end_state].push_back({TransitionType::Epsilon, nfa2.start + offset});
  }
  
  for (int end_state : nfa2.ends) {
    res.ends.insert(end_state + offset);
  }
  return res;
}

NFA Union(const NFA &nfa1, const NFA &nfa2) {
  NFA res;
  res.start = 0;
  res.transitions.push_back({}); // New start state
  
  int offset1 = res.transitions.size();
  for (const auto& trans_list : nfa1.transitions) {
    std::vector<Transition> new_trans_list;
    for (const auto& t : trans_list) {
      new_trans_list.push_back({t.type, t.to + offset1});
    }
    res.transitions.push_back(new_trans_list);
  }
  
  int offset2 = res.transitions.size();
  for (const auto& trans_list : nfa2.transitions) {
    std::vector<Transition> new_trans_list;
    for (const auto& t : trans_list) {
      new_trans_list.push_back({t.type, t.to + offset2});
    }
    res.transitions.push_back(new_trans_list);
  }
  
  res.transitions[0].push_back({TransitionType::Epsilon, nfa1.start + offset1});
  res.transitions[0].push_back({TransitionType::Epsilon, nfa2.start + offset2});
  
  for (int end_state : nfa1.ends) {
    res.ends.insert(end_state + offset1);
  }
  for (int end_state : nfa2.ends) {
    res.ends.insert(end_state + offset2);
  }
  return res;
}

NFA MakeSimple(const char &character) {
  NFA nfa;
  nfa.start = 0;
  nfa.ends.insert(1);
  nfa.transitions.resize(2);
  TransitionType type = (character == 'a' ? TransitionType::a : TransitionType::b);
  nfa.transitions[0].push_back({type, 1});
  return nfa;
}

} // namespace Grammar
