//Decision cpp file
#include "decision_tree.hpp"
#include <random>

namespace {
std::default_random_engine &engine() {
static std::random_device rd;
static std::default_random_engine e(rd());
return e;
}
} //Namespace

std::shared_ptr<DecisionTreeNode> RandomDecision::get_branch(Entity *) {
std::uniform_int_distribution<int> dist(0, 1);
return dist(engine()) == 0 ? _true_node : _false_node;
}

std::shared_ptr<DecisionTreeNode> RandomMultiDecision::get_branch(Entity *) {
std::uniform_int_distribution<size_t> dist(0, _child_nodes.size() - 1);
return _child_nodes[dist(engine())];
}