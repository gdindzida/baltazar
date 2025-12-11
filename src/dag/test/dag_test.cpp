#include "../dag.hpp"
#include <array>
#include <gtest/gtest.h>

namespace baltazar {

class TaskA {
public:
  double operator()(int firstInput, float secondInput) {
    return static_cast<double>(firstInput) + static_cast<double>(secondInput);
  }
};

class TaskB {
public:
  TaskB(int input) : m_value(input) {}

  int operator()() const { return m_value; }

private:
  int m_value;
};

class TaskC {
public:
  TaskC(float input) : m_value(input) {}

  float operator()() const { return m_value; }

private:
  float m_value;
};

struct MyDataType {
  int someNum;
  int someOtherNum;
};

class TaskD {
public:
  std::array<int, 2> operator()(MyDataType firstInput,
                                // NOLINTNEXTLINE
                                std::string secondInput) {
    assert(secondInput == "mystring");
    return {firstInput.someNum, firstInput.someOtherNum};
  }
};

class TaskE {
public:
  // NOLINTNEXTLINE
  TaskE(int firstInput, int secondInput)
      : m_firstValue(firstInput), m_secondValue(secondInput) {}

  MyDataType operator()() { return {m_firstValue, m_secondValue}; }

private:
  int m_firstValue;
  int m_secondValue;
};

class TaskF {
public:
  std::string operator()() { return "mystring"; }
};

class TaskG {
public:
  double operator()(double firstInput, std::array<int, 2> secondInput) {
    return firstInput + static_cast<double>(secondInput[0] + secondInput[1]);
  }

private:
};

const std::map<std::string, size_t> indexMap{
    {"nodeA", 3},  {"nodeB", 5}, {"nodeC", 2}, {"nodeD", 13},
    {"nodeE", 15}, {"nodeF", 9}, {"nodeG", 33}};

TEST(DagTest, ConnectFewNodesAndRunThem) {
  // Arrange
  const int inputB = 2;
  const float inputC = 3.F;

  TaskA taskA;
  TaskB taskB{inputB};
  TaskC taskC{inputC};

  // Act
  dag::Node<2, TaskA> nodeA{taskA, indexMap.at("nodeA")};
  dag::Node<0, TaskB> nodeB{taskB, indexMap.at("nodeB")};
  dag::Node<0, TaskC> nodeC{taskC, indexMap.at("nodeC")};

  nodeA.setDependencyAt<0>(nodeB);
  nodeA.setDependencyAt<1>(nodeC);

  nodeB.run();
  nodeB.setDone();
  nodeC.run();
  nodeC.setDone();
  if (nodeA.isReady()) {
    nodeA.run();
  }

  double retValue = *static_cast<double *>(nodeA.getOutputPtr());

  // Assert
  EXPECT_EQ(retValue, 5.0);
}

TEST(DagTest, ConnectFewNodesAndRunThemButOneDepIsNull) {
  // Arrange
  TaskA taskA;
  TaskB taskB{2};

  // Act & Assert
  dag::Node<2, TaskA> nodeA{taskA, indexMap.at("nodeA")};
  dag::Node<0, TaskB> nodeB{taskB, indexMap.at("nodeB")};

  nodeA.setDependencyAt<0>(nodeB);

  nodeB.run();
  nodeB.setDone();
  EXPECT_DEATH(nodeA.isReady(), ".*");
}

TEST(DagTest, ConnectFewNodesAndRunThemButDepIsNotDone) {
  // Arrange
  const int inputB = 2;
  const float inputC = 3.F;

  TaskA taskA;
  TaskB taskB{inputB};
  TaskC taskC{inputC};

  // Act & Assert
  dag::Node<2, TaskA> nodeA{taskA, indexMap.at("nodeA")};
  dag::Node<0, TaskB> nodeB{taskB, indexMap.at("nodeB")};
  dag::Node<0, TaskC> nodeC{taskC, indexMap.at("nodeC")};

  nodeA.setDependencyAt<0>(nodeB);
  nodeA.setDependencyAt<1>(nodeC);

  nodeB.run();
  nodeB.setDone();
  nodeC.run();
  EXPECT_DEATH(nodeA.run(), ".*");
}

TEST(DagTest, ConnectFewNodesAndRunThemNonConvertibleTypes) {
  // Arrange
  TaskD taskD;
  TaskE taskE{2, 3};
  TaskF taskF;

  // Act
  dag::Node<2, TaskD> nodeD{taskD, indexMap.at("nodeD")};
  dag::Node<0, TaskE> nodeE{taskE, indexMap.at("nodeE")};
  dag::Node<0, TaskF> nodeF{taskF, indexMap.at("nodeF")};

  nodeD.setDependencyAt<0>(nodeE);
  nodeD.setDependencyAt<1>(nodeF);

  nodeE.run();
  nodeE.setDone();
  nodeF.run();
  nodeF.setDone();
  if (nodeD.isReady()) {
    nodeD.run();
  }

  auto retValue = *static_cast<std::array<int, 2> *>(nodeD.getOutputPtr());
  auto *retPtr = static_cast<std::array<int, 2> *>(nodeD.getOutputPtr());

  // Assert
  EXPECT_EQ(retValue[0], 2);
  EXPECT_EQ(retValue[1], 3);
  EXPECT_EQ(retValue[0], (*retPtr)[0]);
  EXPECT_EQ(retValue[1], (*retPtr)[1]);
}

TEST(DagTest, CreateGraphAndGetSortedTasks) {
  // Arrange
  const int inputB = 2;
  const float inputC = 3.F;

  const std::array<size_t, 7> names{indexMap.at("nodeB"), indexMap.at("nodeC"),
                                    indexMap.at("nodeA"), indexMap.at("nodeE"),
                                    indexMap.at("nodeF"), indexMap.at("nodeD"),
                                    indexMap.at("nodeG")};
  TaskA taskA;
  TaskB taskB{inputB};
  TaskC taskC{inputC};
  TaskD taskD;
  TaskE taskE{2, 3};
  TaskF taskF;
  TaskG taskG;

  // Act
  dag::Node<2, TaskA> nodeA{taskA, indexMap.at("nodeA")};
  dag::Node<0, TaskB> nodeB{taskB, indexMap.at("nodeB")};
  dag::Node<0, TaskC> nodeC{taskC, indexMap.at("nodeC")};
  nodeA.setDependencyAt<0>(nodeB);
  nodeA.setDependencyAt<1>(nodeC);

  dag::Node<2, TaskD> nodeD{taskD, indexMap.at("nodeD")};
  dag::Node<0, TaskE> nodeE{taskE, indexMap.at("nodeE")};
  dag::Node<0, TaskF> nodeF{taskF, indexMap.at("nodeF")};
  nodeD.setDependencyAt<0>(nodeE);
  nodeD.setDependencyAt<1>(nodeF);

  dag::Node<2, TaskG> nodeG{taskG, indexMap.at("nodeG")};
  nodeG.setDependencyAt<0>(nodeA);
  nodeG.setDependencyAt<1>(nodeD);

  const size_t nodeListSize = 7;
  dag::NodeList<nodeListSize> nodeList;

  nodeList.addNode(&nodeA);
  nodeList.addNode(&nodeB);
  nodeList.addNode(&nodeC);
  nodeList.addNode(&nodeD);
  nodeList.addNode(&nodeE);
  nodeList.addNode(&nodeF);
  nodeList.addNode(&nodeG);

  nodeList.sortNodes();

  // Assert
  for (int i = 0; i < nodeList.getNumberOfNodes(); ++i) {
    auto *node = nodeList.getNodeAt(i);
    // NOLINTNEXTLINE
    EXPECT_EQ(names[i], nodeList.getNodeAt(i)->getIdentifier());
    // std::cout << nodeList.getNodeAt(i)->name() << "->"
    //           << nodeList.getNodeAt(i)->getDepth() << std::endl;
  }
}

TEST(DagTest, CreateGraphAndGetSortedTasksPerDepth) {
  // Arrange
  const int inputB = 2;
  const float inputC = 3.F;

  const std::array<size_t, 7> names{indexMap.at("nodeB"), indexMap.at("nodeC"),
                                    indexMap.at("nodeE"), indexMap.at("nodeF"),
                                    indexMap.at("nodeA"), indexMap.at("nodeD"),
                                    indexMap.at("nodeG")};
  TaskA taskA;
  TaskB taskB{inputB};
  TaskC taskC{inputC};
  TaskD taskD;
  TaskE taskE{2, 3};
  TaskF taskF;
  TaskG taskG;

  // Act
  dag::Node<2, TaskA> nodeA{taskA, indexMap.at("nodeA")};
  dag::Node<0, TaskB> nodeB{taskB, indexMap.at("nodeB")};
  dag::Node<0, TaskC> nodeC{taskC, indexMap.at("nodeC")};
  nodeA.setDependencyAt<0>(nodeB);
  nodeA.setDependencyAt<1>(nodeC);

  dag::Node<2, TaskD> nodeD{taskD, indexMap.at("nodeD")};
  dag::Node<0, TaskE> nodeE{taskE, indexMap.at("nodeE")};
  dag::Node<0, TaskF> nodeF{taskF, indexMap.at("nodeF")};
  nodeD.setDependencyAt<0>(nodeE);
  nodeD.setDependencyAt<1>(nodeF);

  dag::Node<2, TaskG> nodeG{taskG, indexMap.at("nodeG")};
  nodeG.setDependencyAt<0>(nodeA);
  nodeG.setDependencyAt<1>(nodeD);

  const size_t nodeListSize = 7;
  dag::NodeList<nodeListSize> nodeList;

  nodeList.addNode(&nodeA);
  nodeList.addNode(&nodeB);
  nodeList.addNode(&nodeC);
  nodeList.addNode(&nodeD);
  nodeList.addNode(&nodeE);
  nodeList.addNode(&nodeF);
  nodeList.addNode(&nodeG);

  nodeList.sortNodes(dag::SortType::Depth);

  // Assert
  for (int i = 0; i < nodeList.getNumberOfNodes(); ++i) {
    auto *node = nodeList.getNodeAt(i);
    // NOLINTNEXTLINE
    EXPECT_EQ(names[i], nodeList.getNodeAt(i)->getIdentifier());
    // std::cout << nodeList.getNodeAt(i)->name() << "->"
    //           << nodeList.getNodeAt(i)->getDepth() << std::endl;
  }
}

TEST(DagTest, CreateGraphAndGetSortedTasksPerPriority) {
  // Arrange
  const int inputB = 2;
  const float inputC = 3.F;

  const std::array<size_t, 7> names{indexMap.at("nodeF"), indexMap.at("nodeE"),
                                    indexMap.at("nodeD"), indexMap.at("nodeG"),
                                    indexMap.at("nodeC"), indexMap.at("nodeB"),
                                    indexMap.at("nodeA")};
  TaskA taskA;
  TaskB taskB{inputB};
  TaskC taskC{inputC};
  TaskD taskD;
  TaskE taskE{2, 3};
  TaskF taskF;
  TaskG taskG;

  // Act
  dag::Node<2, TaskA> nodeA{taskA, indexMap.at("nodeA")};
  nodeA.setPriority(1);
  dag::Node<0, TaskB> nodeB{taskB, indexMap.at("nodeB")};
  nodeB.setPriority(2);
  dag::Node<0, TaskC> nodeC{taskC, indexMap.at("nodeC")};
  nodeC.setPriority(3);
  nodeA.setDependencyAt<0>(nodeB);
  nodeA.setDependencyAt<1>(nodeC);

  dag::Node<2, TaskD> nodeD{taskD, indexMap.at("nodeD")};
  // NOLINTNEXTLINE
  nodeD.setPriority(6);
  dag::Node<0, TaskE> nodeE{taskE, indexMap.at("nodeE")};
  // NOLINTNEXTLINE
  nodeE.setPriority(7);
  dag::Node<0, TaskF> nodeF{taskF, indexMap.at("nodeF")};
  // NOLINTNEXTLINE
  nodeF.setPriority(9);
  nodeD.setDependencyAt<0>(nodeE);
  nodeD.setDependencyAt<1>(nodeF);

  dag::Node<2, TaskG> nodeG{taskG, indexMap.at("nodeG")};
  nodeG.setPriority(4);
  nodeG.setDependencyAt<0>(nodeA);
  nodeG.setDependencyAt<1>(nodeD);

  const size_t nodeListSize = 7;
  dag::NodeList<nodeListSize> nodeList;

  nodeList.addNode(&nodeA);
  nodeList.addNode(&nodeB);
  nodeList.addNode(&nodeC);
  nodeList.addNode(&nodeD);
  nodeList.addNode(&nodeE);
  nodeList.addNode(&nodeF);
  nodeList.addNode(&nodeG);

  nodeList.sortNodes(dag::SortType::Priority);

  // Assert
  for (int i = 0; i < nodeList.getNumberOfNodes(); ++i) {
    auto *node = nodeList.getNodeAt(i);
    // NOLINTNEXTLINE
    EXPECT_EQ(names[i], nodeList.getNodeAt(i)->getIdentifier());
    // std::cout << nodeList.getNodeAt(i)->name() << "->"
    //           << nodeList.getNodeAt(i)->getPriority() << std::endl;
  }
}

TEST(DagTest, CreateGraphAndGetSortedTasksPerDepthOrPriority) {
  // Arrange
  const int inputB = 2;
  const float inputC = 3.F;

  const std::array<size_t, 7> names{indexMap.at("nodeB"), indexMap.at("nodeF"),
                                    indexMap.at("nodeE"), indexMap.at("nodeC"),
                                    indexMap.at("nodeA"), indexMap.at("nodeD"),
                                    indexMap.at("nodeG")};
  TaskA taskA;
  TaskB taskB{inputB};
  TaskC taskC{inputC};
  TaskD taskD;
  TaskE taskE{2, 3};
  TaskF taskF;
  TaskG taskG;

  // Act
  dag::Node<2, TaskA> nodeA{taskA, indexMap.at("nodeA")};
  // NOLINTNEXTLINE
  nodeA.setPriority(10);
  dag::Node<0, TaskB> nodeB{taskB, indexMap.at("nodeB")};
  // NOLINTNEXTLINE
  nodeB.setPriority(20);
  dag::Node<0, TaskC> nodeC{taskC, indexMap.at("nodeC")};
  nodeC.setPriority(3);
  nodeA.setDependencyAt<0>(nodeB);
  nodeA.setDependencyAt<1>(nodeC);

  dag::Node<2, TaskD> nodeD{taskD, indexMap.at("nodeD")};
  // NOLINTNEXTLINE
  nodeD.setPriority(6);
  dag::Node<0, TaskE> nodeE{taskE, indexMap.at("nodeE")};
  // NOLINTNEXTLINE
  nodeE.setPriority(7);
  dag::Node<0, TaskF> nodeF{taskF, indexMap.at("nodeF")};
  // NOLINTNEXTLINE
  nodeF.setPriority(9);
  nodeD.setDependencyAt<0>(nodeE);
  nodeD.setDependencyAt<1>(nodeF);

  dag::Node<2, TaskG> nodeG{taskG, indexMap.at("nodeG")};
  nodeG.setPriority(4);
  nodeG.setDependencyAt<0>(nodeA);
  nodeG.setDependencyAt<1>(nodeD);

  const size_t nodeListSize = 7;
  dag::NodeList<nodeListSize> nodeList;

  nodeList.addNode(&nodeA);
  nodeList.addNode(&nodeB);
  nodeList.addNode(&nodeC);
  nodeList.addNode(&nodeD);
  nodeList.addNode(&nodeE);
  nodeList.addNode(&nodeF);
  nodeList.addNode(&nodeG);

  nodeList.sortNodes(dag::SortType::DepthOrPriority);

  // Assert
  for (int i = 0; i < nodeList.getNumberOfNodes(); ++i) {
    auto *node = nodeList.getNodeAt(i);
    // NOLINTNEXTLINE
    EXPECT_EQ(names[i], nodeList.getNodeAt(i)->getIdentifier());
    // std::cout << nodeList.getNodeAt(i)->name() << "->"
    //           << nodeList.getNodeAt(i)->getDepth() << ", "
    //           << nodeList.getNodeAt(i)->getPriority() << std::endl;
  }
}

TEST(DagTest, CreateGraphAndGetSortedTasksPerCustomPriority) {
  // Arrange
  const int inputB = 2;
  const float inputC = 3.F;

  const std::array<size_t, 7> names{indexMap.at("nodeC"), indexMap.at("nodeG"),
                                    indexMap.at("nodeD"), indexMap.at("nodeE"),
                                    indexMap.at("nodeF"), indexMap.at("nodeA"),
                                    indexMap.at("nodeB")};
  TaskA taskA;
  TaskB taskB{inputB};
  TaskC taskC{inputC};
  TaskD taskD;
  TaskE taskE{2, 3};
  TaskF taskF;
  TaskG taskG;

  // Act
  dag::Node<2, TaskA> nodeA{taskA, indexMap.at("nodeA")};
  // NOLINTNEXTLINE
  nodeA.setPriority(10);
  dag::Node<0, TaskB> nodeB{taskB, indexMap.at("nodeB")};
  // NOLINTNEXTLINE
  nodeB.setPriority(20);
  dag::Node<0, TaskC> nodeC{taskC, indexMap.at("nodeC")};
  nodeC.setPriority(3);
  nodeA.setDependencyAt<0>(nodeB);
  nodeA.setDependencyAt<1>(nodeC);

  dag::Node<2, TaskD> nodeD{taskD, indexMap.at("nodeD")};
  // NOLINTNEXTLINE
  nodeD.setPriority(6);
  dag::Node<0, TaskE> nodeE{taskE, indexMap.at("nodeE")};
  // NOLINTNEXTLINE
  nodeE.setPriority(7);
  dag::Node<0, TaskF> nodeF{taskF, indexMap.at("nodeF")};
  // NOLINTNEXTLINE
  nodeF.setPriority(9);
  nodeD.setDependencyAt<0>(nodeE);
  nodeD.setDependencyAt<1>(nodeF);

  dag::Node<2, TaskG> nodeG{taskG, indexMap.at("nodeG")};
  nodeG.setPriority(4);
  nodeG.setDependencyAt<0>(nodeA);
  nodeG.setDependencyAt<1>(nodeD);

  constexpr size_t nodeListSize = 7;
  dag::NodeList<nodeListSize> nodeList;

  nodeList.addNode(&nodeA);
  nodeList.addNode(&nodeB);
  nodeList.addNode(&nodeC);
  nodeList.addNode(&nodeD);
  nodeList.addNode(&nodeE);
  nodeList.addNode(&nodeF);
  nodeList.addNode(&nodeG);

  nodeList.sortNodes(dag::SortType::CustomPriority,
                     [](const dag::INode *first, const dag::INode *second) {
                       return second->getPriority() > first->getPriority();
                     });

  // Assert
  for (int i = 0; i < nodeList.getNumberOfNodes(); ++i) {
    auto *node = nodeList.getNodeAt(i);
    // NOLINTNEXTLINE
    EXPECT_EQ(names[i], nodeList.getNodeAt(i)->getIdentifier());
    // std::cout << nodeList.getNodeAt(i)->name() << "->"
    //           << nodeList.getNodeAt(i)->getDepth() << ", "
    //           << nodeList.getNodeAt(i)->getPriority() << " = "
    //           << nodeList.getNodeAt(i)->getDepth() +
    //                  nodeList.getNodeAt(i)->getPriority()
    //           << std::endl;
  }
}

TEST(DagTest, DetectsCycle) {
  // Arrange
  const int inputB = 2;
  const float inputC = 3.F;

  TaskA taskA;
  TaskB taskB{inputB};
  TaskC taskC{inputC};
  TaskD taskD;
  TaskE taskE{2, 3};
  TaskF taskF;
  TaskG taskG;

  // Act
  dag::Node<2, TaskA> nodeA{taskA, indexMap.at("nodeA")};
  // NOLINTNEXTLINE
  nodeA.setPriority(10);
  dag::Node<0, TaskB> nodeB{taskB, indexMap.at("nodeB")};
  // NOLINTNEXTLINE
  nodeB.setPriority(20);
  dag::Node<0, TaskC> nodeC{taskC, indexMap.at("nodeC")};
  nodeC.setPriority(3);
  nodeA.setDependencyAt<0>(nodeB);

  dag::Node<2, TaskD> nodeD{taskD, indexMap.at("nodeD")};
  // NOLINTNEXTLINE
  nodeD.setPriority(6);
  dag::Node<0, TaskE> nodeE{taskE, indexMap.at("nodeE")};
  // NOLINTNEXTLINE
  nodeE.setPriority(7);
  dag::Node<0, TaskF> nodeF{taskF, indexMap.at("nodeF")};
  // NOLINTNEXTLINE
  nodeF.setPriority(9);
  nodeD.setDependencyAt<0>(nodeE);
  nodeD.setDependencyAt<1>(nodeF);

  dag::Node<2, TaskG> nodeG{taskG, indexMap.at("nodeG")};
  nodeG.setPriority(4);
  nodeG.setDependencyAt<0>(nodeA);
  nodeG.setDependencyAt<1>(nodeD);

  nodeA.setDependencyAt<1>(nodeG);

  const size_t nodeListSize = 7;
  dag::NodeList<nodeListSize> nodeList;
  nodeList.addNode(&nodeA);
  nodeList.addNode(&nodeB);
  nodeList.addNode(&nodeC);
  nodeList.addNode(&nodeD);
  nodeList.addNode(&nodeE);
  nodeList.addNode(&nodeF);
  nodeList.addNode(&nodeG);

  // Act & Assert
  EXPECT_DEATH({ nodeList.sortNodes(); }, ".*");
}

} // namespace baltazar
