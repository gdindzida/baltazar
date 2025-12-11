#include "../core_parallel.hpp"
#include "../core_serial.hpp"

#include <atomic>
#include <gtest/gtest.h>
#include <thread>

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
    m_sum += firstInput + static_cast<double>(secondInput[0] + secondInput[1]);
    return m_sum;
  }

  void set(double value) { m_sum = value; }

private:
  double m_sum{0.0};
};

class CoreTest : public ::testing::Test {
public:
  static constexpr size_t nodeListSize = 7;
  static constexpr int inputB = 2;
  static constexpr float inputC = 3.F;
  static constexpr int firstInputE = 2;
  static constexpr int secondInputE = 6;

protected:
  void SetUp() override { arrangeTest(); }

  void TearDown() override {}

  dag::NodeList<nodeListSize> &getNodes() { return m_nodeList; }

  std::array<size_t, nodeListSize> &getNames() { return m_names; }

  void arrangeTest() {
    const std::array<size_t, 7> m_names{
        m_indexMap["nodeB"], m_indexMap["nodeF"], m_indexMap["nodeE"],
        m_indexMap["nodeC"], m_indexMap["nodeA"], m_indexMap["nodeD"],
        m_indexMap["nodeG"]};

    static dag::Node<2, TaskA> nodeA{m_taskA, m_indexMap["nodeA"]};
    // NOLINTNEXTLINE
    nodeA.setPriority(10);
    static dag::Node<0, TaskB> nodeB{m_taskB, m_indexMap["nodeB"]};
    // NOLINTNEXTLINE
    nodeB.setPriority(20);
    static dag::Node<0, TaskC> nodeC{m_taskC, m_indexMap["nodeC"]};
    nodeC.setPriority(3);
    nodeA.setDependencyAt<0>(nodeB);
    nodeA.setDependencyAt<1>(nodeC);

    static dag::Node<2, TaskD> nodeD{m_taskD, m_indexMap["nodeD"]};
    // NOLINTNEXTLINE
    nodeD.setPriority(6);
    static dag::Node<0, TaskE> nodeE{m_taskE, m_indexMap["nodeE"]};
    // NOLINTNEXTLINE
    nodeE.setPriority(7);
    static dag::Node<0, TaskF> nodeF{m_taskF, m_indexMap["nodeF"]};
    // NOLINTNEXTLINE
    nodeF.setPriority(9);
    nodeD.setDependencyAt<0>(nodeE);
    nodeD.setDependencyAt<1>(nodeF);

    static dag::Node<2, TaskG> nodeG{m_taskG, m_indexMap["nodeG"]};
    m_taskG.set(0.0);
    nodeG = {m_taskG, m_indexMap["nodeG"]};
    nodeG.setPriority(4);
    nodeG.setDependencyAt<0>(nodeA);
    nodeG.setDependencyAt<1>(nodeD);

    m_nodeList.addNode(&nodeA);
    m_nodeList.addNode(&nodeB);
    m_nodeList.addNode(&nodeC);
    m_nodeList.addNode(&nodeD);
    m_nodeList.addNode(&nodeE);
    m_nodeList.addNode(&nodeF);
    m_nodeList.addNode(&nodeG);

    m_nodeList.sortNodes(dag::SortType::DepthOrPriority);
  }

private:
  std::map<std::string, size_t> m_indexMap{{"nodeA", 1},
                                           {"nodeB", 2},
                                           {"nodeC", 3},
                                           {"nodeD", 4},
                                           // NOLINTNEXTLINE
                                           {"nodeE", 5},
                                           // NOLINTNEXTLINE
                                           {"nodeF", 6},
                                           // NOLINTNEXTLINE
                                           {"nodeG", 7}};
  dag::NodeList<nodeListSize> m_nodeList;
  std::array<size_t, nodeListSize> m_names{};
  TaskA m_taskA;
  TaskB m_taskB{inputB};
  TaskC m_taskC{inputC};
  TaskD m_taskD;
  TaskE m_taskE{firstInputE, secondInputE};
  TaskF m_taskF;
  TaskG m_taskG;
};

TEST_F(CoreTest, RunSerialOnce) {
  // Arrange
  std::atomic<bool> stopFlag{};
  core::SerialCoreRunner runner{};
  const int retIndex = 6;

  // Act
  runner.runNodeListSerialOnce(this->getNodes(), stopFlag);

  double retValue = *static_cast<double *>(
      this->getNodes().getNodeAt(retIndex)->getOutputPtr());

  // Assert
  EXPECT_EQ(retValue, 13.0);
}

TEST_F(CoreTest, RunSerialNTimes) {
  // Arrange
  std::atomic<bool> stopFlag{};
  constexpr size_t numberOfIters = 16;
  core::SerialCoreRunner runner{};
  const int retIndex = 6;

  // Act
  runner.runNodeListSerialNTimes(this->getNodes(), stopFlag, numberOfIters);

  double retValue = *static_cast<double *>(
      this->getNodes().getNodeAt(retIndex)->getOutputPtr());

  // Assert
  EXPECT_EQ(retValue, numberOfIters * 13.0);
}

TEST_F(CoreTest, RunSrialeInALoop) {
  // Arrange
  std::atomic<bool> stopFlag{false};
  auto threadFunc = [this, &stopFlag]() {
    core::SerialCoreRunner runner{};
    runner.runNodeListSerialLoop(this->getNodes(), stopFlag);
  };

  // Act
  std::thread testThread(threadFunc);

  std::this_thread::sleep_for(std::chrono::milliseconds(2));
  stopFlag = true;

  // Assert
  testThread.join();
  EXPECT_TRUE(true);
}

TEST_F(CoreTest, RunParallelOnce) {
  // Arrange
  std::atomic<bool> stopFlag{};
  constexpr size_t queueSize = 10;
  const size_t retIndex = 6;

  threadPool::ThreadPool<2, queueSize> tPoll{};
  core::ParallelCoreRunner runner{};

  // Act
  runner.runNodeListParallelOnce(this->getNodes(), tPoll, stopFlag);

  double retValue = *static_cast<double *>(
      this->getNodes().getNodeAt(retIndex)->getOutputPtr());

  // Assert
  EXPECT_EQ(retValue, 13.0);
}

TEST_F(CoreTest, RunParallelNTimes) {
  // Arrange
  std::atomic<bool> stopFlag{};
  constexpr size_t queueSize = 10;
  constexpr size_t numberOfIters = 16;
  threadPool::ThreadPool<2, queueSize> tPoll{};
  core::ParallelCoreRunner runner{};
  const size_t retIndex = 6;

  // Act
  runner.runNodeListParallelNTimes(this->getNodes(), tPoll, stopFlag,
                                   numberOfIters);

  double retValue = *static_cast<double *>(
      this->getNodes().getNodeAt(retIndex)->getOutputPtr());

  // Assert
  EXPECT_EQ(retValue, numberOfIters * 13.0);
}

TEST_F(CoreTest, RunParallelInALoop) {
  // Arrange
  std::atomic<bool> stopFlag{false};
  threadPool::ThreadPool<2, 10> tPoll{};
  auto threadFunc = [this, &stopFlag, &tPoll]() {
    core::ParallelCoreRunner runner{};
    runner.runNodeListParallelLoop(this->getNodes(), tPoll, stopFlag);
  };

  // Act
  std::thread thread(threadFunc);

  std::this_thread::sleep_for(std::chrono::milliseconds(2));
  stopFlag = true;

  // Assert
  thread.join();
  EXPECT_TRUE(true);
}

} // namespace baltazar
