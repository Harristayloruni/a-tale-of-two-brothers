//Decision trees hpp file, used lab 9
#pragma once
#include "ecm.hpp"
#include <functional>
#include <memory>
#include <vector>
class DecisionTreeNode {
public:
  virtual ~DecisionTreeNode() = default;
  virtual void make_decision(Entity *owner) = 0;
};

class BinaryDecision : public DecisionTreeNode {
protected:
  std::shared_ptr<DecisionTreeNode> _true_node;
  std::shared_ptr<DecisionTreeNode> _false_node;
  virtual std::shared_ptr<DecisionTreeNode> get_branch(Entity *owner) = 0;

  public:
  BinaryDecision(std::shared_ptr<DecisionTreeNode> true_node,
                 std::shared_ptr<DecisionTreeNode> false_node)
      : _true_node(std::move(true_node)), _false_node(std::move(false_node)) 
{}
  void make_decision(Entity *owner) override { get_branch(owner)->make_decision(owner); }
};

class MultiDecision : public DecisionTreeNode {
protected:
  std::vector<std::shared_ptr<DecisionTreeNode>> _child_nodes;
  virtual std::shared_ptr<DecisionTreeNode> get_branch(Entity *owner) = 0;
public:
  explicit MultiDecision(const std::vector<std::shared_ptr<DecisionTreeNode>> 
&child_nodes)
      : _child_nodes(child_nodes) {}
  void make_decision(Entity *owner) override { get_branch(owner)->make_decision(owner); }
};

class RandomDecision : public BinaryDecision {
protected:
  std::shared_ptr<DecisionTreeNode> get_branch(Entity *owner) override;
public:
  RandomDecision(std::shared_ptr<DecisionTreeNode> true_node,
                 std::shared_ptr<DecisionTreeNode> false_node)
      : BinaryDecision(std::move(true_node), std::move(false_node)) {}
};

class RandomMultiDecision : public MultiDecision {
protected:
  std::shared_ptr<DecisionTreeNode> get_branch(Entity *owner) override;
public:
  explicit RandomMultiDecision(const 
std::vector<std::shared_ptr<DecisionTreeNode>> &child_nodes)
      : MultiDecision(child_nodes) {}
};

//Added a binary decision driven by any condition
class ConditionDecision : public BinaryDecision {
public:
  using Condition = std::function<bool(Entity *)>;
  ConditionDecision(Condition condition, std::shared_ptr<DecisionTreeNode> 
true_node,
                    std::shared_ptr<DecisionTreeNode> false_node)
      : BinaryDecision(std::move(true_node), std::move(false_node)),
        _condition(std::move(condition)) {}
protected:
  std::shared_ptr<DecisionTreeNode> get_branch(Entity *owner) override {
    return _condition(owner) ? _true_node : _false_node;
  }
private:
  Condition _condition;
};

//Added leaf node that runs an action
class ActionNode : public DecisionTreeNode {
public:
  using Action = std::function<void(Entity *)>;
  explicit ActionNode(Action action) : _action(std::move(action)) {}
  void make_decision(Entity *owner) override { _action(owner); }
private:
  Action _action;
};