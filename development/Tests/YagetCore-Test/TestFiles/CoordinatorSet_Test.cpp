#include "pch.h"

#include "YagetCore.h"
#include "Components/CoordinatorSet.h"
#include "Components/GameSystem.h"
#include "Components/SystemsCoordinator.h"
#include "GameSystem/Messaging.h"

#include <gtest/gtest.h>

#include "TestHelpers/TestHelpers.h"
#include "Meta/CompilerAlgo.h"
#include "Metrics/Concurrency.h"

#include "LoggerCpp/Manager.h"

//CHECK_EQUAL(expected, actual);

class CoordinatorSet : public ::testing::Test
{
protected:
    // void SetUp() override {}
    // void TearDown() override {}

private:
    //yaget::test::Environment mEnvironment;
};


namespace TestObjects
{
    using Messaging = yaget::comp::gs::Messaging<std::shared_ptr<char>>;

    // components for testing
    struct Acomponent { static constexpr int Capacity = 512; size_t mDummy = 0; size_t mCounter = 0; std::string mText = "Acomponent"; };
    struct Bcomponent { static constexpr int Capacity = 512; size_t mDummy = 0; size_t mCounter = 0; std::string mText = "Bcomponent"; };
    struct Ccomponent { static constexpr int Capacity = 512; size_t mDummy = 0; size_t mCounter = 0; std::string mText = "Ccomponent"; };
    struct Dcomponent { static constexpr int Capacity = 512; size_t mDummy = 0; size_t mCounter = 0; std::string mText = "Dcomponent"; };
    struct Ecomponent { static constexpr int Capacity = 512; size_t mDummy = 0; size_t mCounter = 0; std::string mText = "Ecomponent"; };
    struct Fcomponent { static constexpr int Capacity = 512; size_t mDummy = 0; size_t mCounter = 0; std::string mText = "Fcomponent"; };

    struct Gcomponent { static constexpr int Capacity = 1;  size_t mDummy = 0; size_t mCounter = 0; std::string mText = "Gcomponent"; };

    // coordinator setup
    using Entity = yaget::comp::RowPolicy<Acomponent*, Bcomponent*, Ccomponent*, Dcomponent*>;

    using EntityCoordinator = yaget::comp::Coordinator<Entity>;

    using EntityCoordinatorSet = yaget::comp::CoordinatorSet<EntityCoordinator>;

    class ABCD_EntitySystem : public yaget::comp::gs::GameSystem<EntityCoordinatorSet, yaget::comp::gs::NoEndMarker, Messaging, Acomponent*, Bcomponent*, Ccomponent*, Dcomponent*>
    {
    public:
        ABCD_EntitySystem(Messaging& messaging, yaget::Application& app, EntityCoordinatorSet& coordinatorSet)
            : GameSystem("ABCD_EntitySystem", messaging, app, [this](auto&&... params) {OnUpdate(params...); }, coordinatorSet, true)
        { }

        int mEntityCounter = 0;

    private:
        void OnUpdate(yaget::comp::Id_t id, const yaget::time::GameClock& gameClock, yaget::metrics::Channel& channel, Acomponent* aComponent, Bcomponent* bComponent, Ccomponent* cComponent, Dcomponent* dComponent)
        {
            id;
            gameClock;
            channel;
            aComponent;
            bComponent;
            cComponent;
            dComponent;

            mEntityCounter++;
        }
    };

    class AC_EntitySystem : public yaget::comp::gs::GameSystem<EntityCoordinatorSet, yaget::comp::gs::NoEndMarker, Messaging, Acomponent*, Ccomponent*>
    {
    public:
        AC_EntitySystem(Messaging& messaging, yaget::Application& app, EntityCoordinatorSet& coordinatorSet)
            : GameSystem("AD_EntitySystem", messaging, app, [this](auto&&... params) {OnUpdate(params...); }, coordinatorSet, true)
        { }

        int mEntityCounter = 0;

    private:
        void OnUpdate(yaget::comp::Id_t id, const yaget::time::GameClock& gameClock, yaget::metrics::Channel& channel, Acomponent* aComponent, Ccomponent* cComponent)
        {
            id;
            gameClock;
            channel;
            aComponent;
            cComponent;

            mEntityCounter++;
        }
    };

    class A_EntitySystem : public yaget::comp::gs::GameSystem<EntityCoordinatorSet, yaget::comp::gs::NoEndMarker, Messaging, Acomponent*>
    {
    public:
        A_EntitySystem(Messaging& messaging, yaget::Application& app, EntityCoordinatorSet& coordinatorSet)
            : GameSystem("A_EntitySystem", messaging, app, [this](auto&&... params) {OnUpdate(params...); }, coordinatorSet, true)
        { }

        int mEntityCounter = 0;

    private:
        void OnUpdate(yaget::comp::Id_t id, const yaget::time::GameClock& gameClock, yaget::metrics::Channel& channel, Acomponent* aComponent)
        {
            id;
            gameClock;
            channel;
            aComponent;

            mEntityCounter++;
        }
    };

    namespace internal
    {
        using SystemsCoordinatorE = yaget::comp::gs::SystemsCoordinator<EntityCoordinatorSet, Messaging, yaget::Application, ABCD_EntitySystem, AC_EntitySystem, A_EntitySystem>;
    }

    class EntitySystemsCoordinator : public internal::SystemsCoordinatorE
    {
    public:
        EntitySystemsCoordinator(Messaging& m, yaget::Application& app)
            : internal::SystemsCoordinatorE(m, app)
        { }

        ~EntitySystemsCoordinator()
        { }
    };

    using SystemsCoordinatorCapacity = yaget::comp::gs::SystemsCoordinator<EntityCoordinatorSet, Messaging, yaget::Application/*, ABCD_EntitySystem, AC_EntitySystem*/, A_EntitySystem>;


    const int kMaxItems = 10000;
    std::array<TestObjects::Acomponent, kMaxItems> memory{};

    //---------------------------------------------------------------------------------------------------
    //---------------------------------------------------------------------------------------------------
    // data used in fixing CoordinatorSet from just one and remove hana

    // full item can be composed from A, B, C, D, E, F... these components are grouped into Coordinators,
    // each Coordinator can be RowPolicy and/or GlobalRowPolicy, where only one Coordinator be of type GlobalRowPolicy
    using BaseEntity = yaget::comp::RowPolicy<Acomponent*, Bcomponent*, Ccomponent*, Dcomponent*>;
    using BaseEntityCoordinator = yaget::comp::Coordinator<BaseEntity>;

    using BuffedEntity = yaget::comp::RowPolicy<Ecomponent*, Fcomponent*>;
    using BuffedEntityCoordinator = yaget::comp::Coordinator<BuffedEntity>;

    using GlobalEntity = yaget::comp::GlobalRowPolicy<Gcomponent*>;
    using GlobalEntityCoordinator = yaget::comp::Coordinator<GlobalEntity>;

    using KnightEntityCoordinatorSet = yaget::comp::CoordinatorSet<BaseEntityCoordinator, BuffedEntityCoordinator, GlobalEntityCoordinator>;

    namespace internalc
    {
    }

} // namespace TestObjects


//#include <tuple>

TEST_F(CoordinatorSet, CoordinatorSet2)
{
    using namespace yaget;

    platform::DisregardAttachedDebugger();

	IdGameCache idGameCache(nullptr);
    TestObjects::KnightEntityCoordinatorSet knightEntities(nullptr, nullptr);
    auto itemId = idspace::get_burnable(idGameCache);

    auto& coordinatorABCD = knightEntities.GetCoordinator<TestObjects::BaseEntity>();
    auto& coordinatorEF = knightEntities.GetCoordinator<TestObjects::BuffedEntity>();
    auto& coordinatorG = knightEntities.GetCoordinator<TestObjects::GlobalEntity>();

    auto gComp = coordinatorG.AddComponent<TestObjects::Gcomponent>(comp::GLOBAL_ID_MARKER);
    EXPECT_THROW(coordinatorG.AddComponent<TestObjects::Gcomponent>(itemId), ex::bad_init);

    EXPECT_THROW(coordinatorABCD.AddComponent<TestObjects::Acomponent>(comp::GLOBAL_ID_MARKER), ex::bad_init);
    auto aComp1 = coordinatorABCD.AddComponent<TestObjects::Acomponent>(itemId);
    coordinatorABCD.AddComponent<TestObjects::Bcomponent>(itemId);
    coordinatorABCD.AddComponent<TestObjects::Ccomponent>(itemId);
    coordinatorABCD.AddComponent<TestObjects::Dcomponent>(itemId);

    coordinatorEF.AddComponent<TestObjects::Ecomponent>(itemId);
    coordinatorEF.AddComponent<TestObjects::Fcomponent>(itemId);

    itemId = idspace::get_burnable(idGameCache);
    auto aComp2 = coordinatorABCD.AddComponent<TestObjects::Acomponent>(itemId);
    coordinatorABCD.AddComponent<TestObjects::Bcomponent>(itemId);
    coordinatorABCD.AddComponent<TestObjects::Ccomponent>(itemId);
    coordinatorABCD.AddComponent<TestObjects::Dcomponent>(itemId);

    coordinatorEF.AddComponent<TestObjects::Ecomponent>(itemId);
    coordinatorEF.AddComponent<TestObjects::Fcomponent>(itemId);

    //using RequestedRow = std::tuple<TestObjects::Bcomponent*, TestObjects::Ccomponent*, TestObjects::Dcomponent*, TestObjects::Ecomponent*, TestObjects::Gcomponent*>;
    using RequestedRow = std::tuple<TestObjects::Acomponent*, TestObjects::Gcomponent*>;

    const auto numProcessed = knightEntities.ForEach<RequestedRow>([](comp::Id_t id, auto components)
    {
        auto& [aComponent, gComponent] = components;

        ++aComponent->mCounter;
        ++gComponent->mCounter;
        return true;
    });

    EXPECT_EQ(1, aComp1->mCounter);
    EXPECT_EQ(1, aComp1->mCounter);
    EXPECT_EQ(2, gComp->mCounter);
}


TEST_F(CoordinatorSet, ComponentAccess)
{
    using namespace yaget;

    test::ApplicationFramework<TestObjects::Messaging, items::SetupBlankDirector, TestObjects::EntitySystemsCoordinator> testerFramework("ComponentAccess");

    auto& idGameCache = testerFramework.Ids();
    auto& entitySystemsCoordinator = testerFramework.SystemsCoordinator();
    auto& entityCoordinator = entitySystemsCoordinator;//.GetCoordinator<TestObjects::Entity>();
     
    // item #1
    comp::Id_t itemId = idspace::get_burnable(idGameCache);
    entityCoordinator.AddComponent<TestObjects::Acomponent>(itemId);
    entityCoordinator.AddComponent<TestObjects::Bcomponent>(itemId);
    entityCoordinator.AddComponent<TestObjects::Ccomponent>(itemId);
    entityCoordinator.AddComponent<TestObjects::Dcomponent>(itemId);

    // item #2
    itemId = idspace::get_burnable(idGameCache);
    entityCoordinator.AddComponent<TestObjects::Acomponent>(itemId);
    entityCoordinator.AddComponent<TestObjects::Bcomponent>(itemId);
    entityCoordinator.AddComponent<TestObjects::Ccomponent>(itemId);
    entityCoordinator.AddComponent<TestObjects::Dcomponent>(itemId);

    // item #3
    itemId = idspace::get_burnable(idGameCache);
    entityCoordinator.AddComponent<TestObjects::Acomponent>(itemId);

    // item #4
    itemId = idspace::get_burnable(idGameCache);
    entityCoordinator.AddComponent<TestObjects::Bcomponent>(itemId);

    // item #5
    itemId = idspace::get_burnable(idGameCache);
    entityCoordinator.AddComponent<TestObjects::Ccomponent>(itemId);

    // item #6
    itemId = idspace::get_burnable(idGameCache);
    entityCoordinator.AddComponent<TestObjects::Dcomponent>(itemId);

    // item #7
    itemId = idspace::get_burnable(idGameCache);
    entityCoordinator.AddComponent<TestObjects::Acomponent>(itemId);
    entityCoordinator.AddComponent<TestObjects::Dcomponent>(itemId);

    // item #8
    itemId = idspace::get_burnable(idGameCache);
    entityCoordinator.AddComponent<TestObjects::Bcomponent>(itemId);
    entityCoordinator.AddComponent<TestObjects::Ccomponent>(itemId);

    // item #9
    itemId = idspace::get_burnable(idGameCache);
    entityCoordinator.AddComponent<TestObjects::Acomponent>(itemId);
    entityCoordinator.AddComponent<TestObjects::Bcomponent>(itemId);
    entityCoordinator.AddComponent<TestObjects::Ccomponent>(itemId);

    // item #10
    itemId = idspace::get_burnable(idGameCache);
    entityCoordinator.AddComponent<TestObjects::Bcomponent>(itemId);
    entityCoordinator.AddComponent<TestObjects::Ccomponent>(itemId);
    entityCoordinator.AddComponent<TestObjects::Dcomponent>(itemId);

    // item #11
    itemId = idspace::get_burnable(idGameCache);
    entityCoordinator.AddComponent<TestObjects::Acomponent>(itemId);
    entityCoordinator.AddComponent<TestObjects::Bcomponent>(itemId);

    // item #12
    itemId = idspace::get_burnable(idGameCache);
    entityCoordinator.AddComponent<TestObjects::Acomponent>(itemId);
    entityCoordinator.AddComponent<TestObjects::Ccomponent>(itemId);

    time::GameClock gameClock;
    metrics::Channel channel("Test");

    entitySystemsCoordinator.Tick(gameClock, channel);

    const auto& systemABCD = entitySystemsCoordinator.GetGameSystem<TestObjects::ABCD_EntitySystem>();
    EXPECT_EQ(2, systemABCD.mEntityCounter);

    const auto& systemAC = entitySystemsCoordinator.GetGameSystem<TestObjects::AC_EntitySystem>();
    EXPECT_EQ(4, systemAC.mEntityCounter);

    const auto& systemA = entitySystemsCoordinator.GetGameSystem<TestObjects::A_EntitySystem>();
    EXPECT_EQ(7, systemA.mEntityCounter);
}


TEST_F(CoordinatorSet, ComponentCapacity)
{
    using namespace yaget;

    ylog::Manager::AddOverrideFilter(LOG_TAG("TEST"));

    test::ApplicationFramework<TestObjects::Messaging, items::SetupBlankDirector, TestObjects::SystemsCoordinatorCapacity> testerFramework("ComponentCapacity");

    auto& entitySystemsCoordinator = testerFramework.SystemsCoordinator();

    const auto ScoperUnit = time::kMicrosecondUnit;
    {
        metrics::Channel channel("ComponentCapacity.Adding");

        auto& idGameCache = testerFramework.Ids();
        auto& entityCoordinator = entitySystemsCoordinator;//.GetCoordinator<TestObjects::Entity>();

        const auto& message = std::format("Creating '{}' entities", conv::ToThousandsSep(TestObjects::kMaxItems));
        metrics::TimeScoper<ScoperUnit> intTimer("TEST", message.c_str());

        for (auto i = 0; i < TestObjects::kMaxItems; ++i)
        {
            comp::Id_t itemId = idspace::get_burnable(idGameCache);

            entityCoordinator.AddComponent<TestObjects::Acomponent>(itemId);
            entityCoordinator.AddComponent<TestObjects::Bcomponent>(itemId);
            entityCoordinator.AddComponent<TestObjects::Ccomponent>(itemId);
            entityCoordinator.AddComponent<TestObjects::Dcomponent>(itemId);
        }
    }

    const int kNumTicks = 20;
    {
        int accumulator = 0;
        const time::Microsecond_t kFixedDeltaTime = time::kDeltaTime_60;

        time::GameClock gameClock;
        metrics::Channel channel("ComponentCapacity.Tick");

        for (int i = 0; i < kNumTicks; ++i)
        {
            const auto& message = std::format("Tick {}: Ticking '{}' entities", i, conv::ToThousandsSep(TestObjects::kMaxItems));
            metrics::TimeScoper<ScoperUnit> intTimer("TEST", message.c_str());
            intTimer.SetAccumulator(&accumulator);

            entitySystemsCoordinator.Tick(gameClock, channel);

            gameClock.Tick(kFixedDeltaTime);
        }

        float avgTick = (accumulator * 1.0f) / kNumTicks;
        YLOG_INFO("TEST", "Average Tick %s (%s) after %d tries.", conv::ToThousandsSep(avgTick).c_str(), metrics::UnitName(ScoperUnit).c_str(), kNumTicks);
    }

    size_t counter = 0;
    //{
    //    auto& entityCoordinator = entitySystemsCoordinator;//.GetCoordinator<TestObjects::Entity>();
    //    auto& allocator = entityCoordinator.GetAllocator<TestObjects::Acomponent>();

    //    metrics::Channel channel("ComponentCapacity.Iterator");

    //    for (int i = 0; i < kNumTicks; ++i)
    //    {
    //        metrics::Channel channel(std::format("Iterator pass '{}'", i));

    //        for (const auto& it : allocator)
    //        {
    //            //const auto& message = std::format("Processing '{}' entity", it.mDummy);
    //            //metrics::Channel systemChannel(message, YAGET_METRICS_CHANNEL_FILE_LINE);

    //            counter += it.mDummy;
    //        }
    //    }
    //}

    {
        //std::array<TestObjects::Acomponent, kMaxItems> memory{};

        for (size_t i = 0; i < TestObjects::kMaxItems; ++i)
        {
            TestObjects::memory[i] = { i, 0, "" };
        }

        metrics::Channel channel("ComponentCapacity.RawArray");

        for (int t = 0; t < kNumTicks; ++t)
        {
            metrics::Channel channelTick(std::format("For loop pass '{}'", t));

            for (size_t i = 0; i < TestObjects::kMaxItems; ++i)
            {
                const auto& element = TestObjects::memory[i];

                counter += element.mCounter;

                //metrics::Channel channelFor(std::format("Processing '{}' element", element.mDummy), YAGET_METRICS_CHANNEL_FILE_LINE);
            }
        }
    }

    YLOG_INFO("TEST", "Counter is: '%d'", counter);
}


TEST_F(CoordinatorSet, ComponentMetaTypes)
{
    using BasedTestRow = std::tuple<TestObjects::Acomponent*, TestObjects::Ccomponent*>;
    using BuffedTestRow = std::tuple<TestObjects::Ecomponent*, TestObjects::Fcomponent*>;
    using GlobalTestRow = std::tuple<TestObjects::Gcomponent*>;

    using MixLocalRow = std::tuple<TestObjects::Acomponent*, TestObjects::Ccomponent*, TestObjects::Ecomponent*, TestObjects::Fcomponent*>;
    using MixGlobalLocalRow = std::tuple<TestObjects::Acomponent*, TestObjects::Ccomponent*, TestObjects::Gcomponent*>;

    auto validIndex = yaget::comp::metatypes::coordinator_index_for_components<BasedTestRow, TestObjects::KnightEntityCoordinatorSet>;
    EXPECT_NE(yaget::comp::metatypes::InvalidCoordinatorIndex, validIndex);

    validIndex = yaget::comp::metatypes::coordinator_index_for_components<BuffedTestRow, TestObjects::KnightEntityCoordinatorSet>;
    EXPECT_NE(yaget::comp::metatypes::InvalidCoordinatorIndex, validIndex);

    validIndex = yaget::comp::metatypes::coordinator_index_for_components<GlobalTestRow, TestObjects::KnightEntityCoordinatorSet>;
    EXPECT_NE(yaget::comp::metatypes::InvalidCoordinatorIndex, validIndex);

    validIndex = yaget::comp::metatypes::coordinator_index_for_components<MixLocalRow, TestObjects::KnightEntityCoordinatorSet>;
    EXPECT_EQ(yaget::comp::metatypes::InvalidCoordinatorIndex, validIndex);

    validIndex = yaget::comp::metatypes::coordinator_index_for_components<MixGlobalLocalRow, TestObjects::KnightEntityCoordinatorSet>;
    EXPECT_EQ(yaget::comp::metatypes::InvalidCoordinatorIndex, validIndex);

    EXPECT_TRUE((yaget::comp::metatypes::is_coordinator_set<TestObjects::KnightEntityCoordinatorSet>));

    auto coordinatorIndex = yaget::comp::metatypes::coordinator_index_v<TestObjects::Acomponent, TestObjects::KnightEntityCoordinatorSet>;
    EXPECT_EQ(0, coordinatorIndex);

    coordinatorIndex = yaget::comp::metatypes::coordinator_index_v<TestObjects::Ecomponent, TestObjects::KnightEntityCoordinatorSet>;
    EXPECT_EQ(1, coordinatorIndex);

    coordinatorIndex = yaget::comp::metatypes::coordinator_index_v<TestObjects::Gcomponent, TestObjects::KnightEntityCoordinatorSet>;
    EXPECT_EQ(2, coordinatorIndex);

    auto validComponent = yaget::comp::metatypes::component_global_v<TestObjects::Gcomponent, TestObjects::KnightEntityCoordinatorSet>;
    EXPECT_TRUE(validComponent);

    validComponent = yaget::comp::metatypes::component_global_v<TestObjects::Acomponent, TestObjects::KnightEntityCoordinatorSet>;
    EXPECT_FALSE(validComponent);

    validComponent = yaget::comp::metatypes::component_local_v<TestObjects::Gcomponent, TestObjects::KnightEntityCoordinatorSet>;
    EXPECT_FALSE(validComponent);

    validComponent = yaget::comp::metatypes::component_local_v<TestObjects::Acomponent, TestObjects::KnightEntityCoordinatorSet>;
    EXPECT_TRUE(validComponent);

    using GlobalRow = yaget::comp::metatypes::global_components_row_t<TestObjects::KnightEntityCoordinatorSet>;
    auto compareResult = std::is_same_v<TestObjects::GlobalEntity::Row, GlobalRow>;
    EXPECT_TRUE(compareResult);

    using ExpectedLocalRow = yaget::meta::tuple_cat_t<TestObjects::BaseEntity::Row, TestObjects::BuffedEntity::Row>;
    using LocalRow = yaget::comp::metatypes::local_components_row_t<TestObjects::KnightEntityCoordinatorSet>;

    compareResult = std::is_same_v<ExpectedLocalRow, LocalRow>;
    EXPECT_TRUE(compareResult);

    compareResult = std::is_same_v<TestObjects::GlobalEntity::Row, LocalRow>;
    EXPECT_FALSE(compareResult);
}