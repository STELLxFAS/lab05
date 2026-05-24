#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "Transaction.h"
#include "Account.h"

using ::testing::_;
using ::testing::Return;

class MockAccount : public Account {
public:
    MockAccount(int id, int balance) : Account(id, balance) {}
    MOCK_METHOD(int, GetBalance, (), (const, override));
    MOCK_METHOD(void, ChangeBalance, (int), (override));
    MOCK_METHOD(void, Lock, (), (override));
    MOCK_METHOD(void, Unlock, (), (override));
};

TEST(TransactionTest, DefaultFee) {
    Transaction tx;
    EXPECT_EQ(tx.fee(), 1);
}

TEST(TransactionTest, Make_SameAccount_Throws) {
    Transaction tx;
    Account acc(1, 100);
    EXPECT_THROW(tx.Make(acc, acc, 200), std::logic_error);
}

TEST(TransactionTest, Make_NegativeSum_Throws) {
    Transaction tx;
    Account from(1, 100), to(2, 100);
    EXPECT_THROW(tx.Make(from, to, -10), std::invalid_argument);
}

TEST(TransactionTest, Make_SumLessThan100_Throws) {
    Transaction tx;
    Account from(1, 100), to(2, 100);
    EXPECT_THROW(tx.Make(from, to, 99), std::logic_error);
}

TEST(TransactionMockTest, Make_CallsLockUnlock_OnSuccess) {
    Transaction tx;
    MockAccount from(1, 1000);
    MockAccount to(2, 1000);
    ON_CALL(to, GetBalance()).WillByDefault(Return(1200));
    ON_CALL(from, GetBalance()).WillByDefault(Return(1000));
    EXPECT_CALL(from, Lock()).Times(1);
    EXPECT_CALL(to, Lock()).Times(1);
    EXPECT_CALL(to, ChangeBalance(200)).Times(1);
    EXPECT_CALL(to, ChangeBalance(-201)).Times(1);
    EXPECT_CALL(from, ChangeBalance(_)).Times(0);
    EXPECT_CALL(from, Unlock()).Times(1);
    EXPECT_CALL(to, Unlock()).Times(1);
    bool result = tx.Make(from, to, 200);
    EXPECT_TRUE(result);
}

TEST(TransactionMockTest, Make_CallsRollback_OnDebitFail) {
    Transaction tx;
    MockAccount from(1, 1000);
    MockAccount to(2, 0);
    ON_CALL(from, GetBalance()).WillByDefault(Return(1000));
    ON_CALL(to, GetBalance()).WillByDefault(Return(0));
    EXPECT_CALL(from, Lock()).Times(1);
    EXPECT_CALL(to, Lock()).Times(1);
    EXPECT_CALL(to, ChangeBalance(100)).Times(1);
    EXPECT_CALL(to, ChangeBalance(-100)).Times(1);
    EXPECT_CALL(from, Unlock()).Times(1);
    EXPECT_CALL(to, Unlock()).Times(1);
    bool result = tx.Make(from, to, 100);
    EXPECT_FALSE(result);
}

TEST(TransactionMockTest, Make_DoesNotCallLockUnlock_OnValidationFail) {
    Transaction tx;
    MockAccount acc(1, 100);
    EXPECT_CALL(acc, Lock()).Times(0);
    EXPECT_CALL(acc, Unlock()).Times(0);
    EXPECT_CALL(acc, ChangeBalance(_)).Times(0);
    EXPECT_THROW(tx.Make(acc, acc, 200), std::logic_error);
}

TEST(TransactionMockTest, Make_EarlyReturn_WhenFeeTooHigh) {
    Transaction tx;
    tx.set_fee(60);
    MockAccount from(1, 1000);
    MockAccount to(2, 100);
    EXPECT_CALL(from, Lock()).Times(0);
    EXPECT_CALL(to, Lock()).Times(0);
    EXPECT_CALL(from, ChangeBalance(_)).Times(0);
    EXPECT_CALL(to, ChangeBalance(_)).Times(0);
    EXPECT_CALL(from, Unlock()).Times(0);
    EXPECT_CALL(to, Unlock()).Times(0);
    bool result = tx.Make(from, to, 100);
    EXPECT_FALSE(result);
}
