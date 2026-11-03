/******************************************************************************
 * $HeadURL: $
 * $Id: $
 *
 * Project       : SUP - OAC-TREE-SERVER
 *
 * Description   : Unit test code
 *
 * Author        : Walter Van Herck (IO)
 *
 * Copyright (c) : 2010-2026 ITER Organization,
 *                 CS 90 046
 *                 13067 St. Paul-lez-Durance Cedex
 *                 France
 * SPDX-License-Identifier: MIT
 *
 * This file is part of ITER CODAC software.
 * For the terms and conditions of redistribution or use of this software
 * refer to the file LICENSE located in the top level directory
 * of the distribution package.
 ******************************************************************************/

#include "unit_test_helper.h"

#include <sup/oac-tree-server/automation_server.h>
#include <sup/oac-tree-server/exceptions.h>
#include <sup/oac-tree-server/base/oac_tree_protocol.h>

#include <sup/oac-tree-server/base/server_job_info_io.h>

#include <sup/oac-tree/constants.h>
#include <sup/oac-tree/procedure.h>
#include <sup/oac-tree/sequence_parser.h>

#include <gtest/gtest.h>

using namespace sup::oac_tree_server;

const std::string kTestPrefix = "AutomationServerTests";

namespace
{
// Job info IO that keeps track of the number of live instances.
class CountedJobInfoIO : public ServerJobInfoIO
{
public:
  CountedJobInfoIO(const std::string& job_prefix, sup::dto::uint32 n_vars,
                   IAnyValueManager& av_manager)
    : ServerJobInfoIO{job_prefix, n_vars, av_manager}
  {
    ++m_live_count;
  }
  ~CountedJobInfoIO() override { --m_live_count; }
  static int m_live_count;
};
int CountedJobInfoIO::m_live_count = 0;

class CountingServerProtocolFactory : public UnitTestHelper::TestServerProtocolFactory
{
public:
  using UnitTestHelper::TestServerProtocolFactory::TestServerProtocolFactory;
  std::unique_ptr<sup::oac_tree::IJobInfoIO> CreateJobInfoIO(sup::dto::uint32 job_idx,
                                                             sup::dto::uint32 n_vars) override
  {
    return std::make_unique<CountedJobInfoIO>(CreateJobPrefix(GetServerId(), job_idx), n_vars,
                                              m_counting_av_mgr);
  }

private:
  UnitTestHelper::TestAnyValueManager m_counting_av_mgr;
};
}  // unnamed namespace

class AutomationServerTests : public ::testing::Test
{
protected:
  AutomationServerTests() = default;
  virtual ~AutomationServerTests() = default;
};

TEST_F(AutomationServerTests, ServerWithoutProcedures)
{
  using sup::oac_tree::JobCommand;
  const std::string prefix = "AutomationServerTests:Empty";
  UnitTestHelper::TestServerProtocolFactory test_server_protocol_factory{prefix};
  AutomationServer auto_server{test_server_protocol_factory};
  EXPECT_EQ(auto_server.GetServerPrefix(), prefix);
  EXPECT_EQ(auto_server.GetNumberOfJobs(), 0);
  try {
    auto_server.GetJobInfo(0);
  } catch (InvalidOperationException& e) {
    EXPECT_STREQ(e.what(), "AutomationServer::GetJob(): index out of bounds; requesting0 out of 0 jobs");
  }
  EXPECT_THROW(auto_server.SendJobCommand(0, JobCommand::kStart), InvalidOperationException);
}

TEST_F(AutomationServerTests, ServerWithOneProcedure)
{
  using sup::oac_tree::JobCommand;
  const std::string prefix = "AutomationServerTests:Single";
  const auto procedure_string = UnitTestHelper::CreateProcedureString(kLongWaitProcedureBody);
  auto proc = sup::oac_tree::ParseProcedureString(procedure_string);
  ASSERT_NE(proc.get(), nullptr);
  UnitTestHelper::TestServerProtocolFactory test_server_protocol_factory{prefix};
  AutomationServer auto_server{test_server_protocol_factory};
  auto_server.AddJob(std::move(proc));
  EXPECT_EQ(auto_server.GetServerPrefix(), prefix);
  EXPECT_EQ(auto_server.GetNumberOfJobs(), 1);
  const auto& job_info = auto_server.GetJobInfo(0);
  EXPECT_EQ(job_info.GetProcedureName(), "Common header");
  EXPECT_EQ(job_info.GetNumberOfVariables(), 0);
  EXPECT_THROW(auto_server.GetJobInfo(1), InvalidOperationException);
  EXPECT_NO_THROW(auto_server.SendJobCommand(0, JobCommand::kStart));
  EXPECT_THROW(auto_server.SendJobCommand(1, JobCommand::kStart), InvalidOperationException);
}

TEST_F(AutomationServerTests, AddJobWithFailingSetup)
{
  using sup::oac_tree::JobCommand;
  CountingServerProtocolFactory factory{"AutomationServerTests:FailingSetup"};
  AutomationServer auto_server{factory};

  // Procedure whose setup fails: the server must be left unchanged
  auto bad_proc = std::make_unique<sup::oac_tree::Procedure>();
  EXPECT_TRUE(bad_proc->AddAttribute(sup::oac_tree::kTickTimeoutAttributeName, "cannot_parse"));
  EXPECT_THROW(auto_server.AddJob(std::move(bad_proc)), sup::oac_tree::ProcedureSetupException);
  EXPECT_EQ(auto_server.GetNumberOfJobs(), 0);
  EXPECT_EQ(CountedJobInfoIO::m_live_count, 0);

  // The server remains usable
  const auto procedure_string = UnitTestHelper::CreateProcedureString(kLongWaitProcedureBody);
  auto proc = sup::oac_tree::ParseProcedureString(procedure_string);
  ASSERT_NE(proc.get(), nullptr);
  EXPECT_NO_THROW(auto_server.AddJob(std::move(proc)));
  EXPECT_EQ(auto_server.GetNumberOfJobs(), 1);
  EXPECT_EQ(CountedJobInfoIO::m_live_count, 1);
  EXPECT_NO_THROW(auto_server.SendJobCommand(0, JobCommand::kStart));
}

TEST_F(AutomationServerTests, ServerWithTwoProcedures)
{
  using sup::oac_tree::JobCommand;
  const std::string prefix = "AutomationServerTests:Two";
  const auto procedure_string = UnitTestHelper::CreateProcedureString(kLongWaitProcedureBody);
  auto proc_1 = sup::oac_tree::ParseProcedureString(procedure_string);
  ASSERT_NE(proc_1.get(), nullptr);
  auto proc_2 = sup::oac_tree::ParseProcedureString(procedure_string);
  ASSERT_NE(proc_2.get(), nullptr);
  UnitTestHelper::TestServerProtocolFactory test_server_protocol_factory{prefix};
  AutomationServer auto_server{test_server_protocol_factory};
  auto_server.AddJob(std::move(proc_1));
  auto_server.AddJob(std::move(proc_2));
  EXPECT_EQ(auto_server.GetServerPrefix(), prefix);
  EXPECT_EQ(auto_server.GetNumberOfJobs(), 2);
  const auto& job_info_1 = auto_server.GetJobInfo(0);
  EXPECT_EQ(job_info_1.GetProcedureName(), "Common header");
  EXPECT_EQ(job_info_1.GetNumberOfVariables(), 0);
  const auto& job_info_2 = auto_server.GetJobInfo(1);
  EXPECT_EQ(job_info_2.GetProcedureName(), "Common header");
  EXPECT_EQ(job_info_2.GetNumberOfVariables(), 0);
  EXPECT_THROW(auto_server.GetJobInfo(2), InvalidOperationException);
  EXPECT_NO_THROW(auto_server.SendJobCommand(0, JobCommand::kStart));
  EXPECT_NO_THROW(auto_server.SendJobCommand(1, JobCommand::kStart));
  EXPECT_THROW(auto_server.SendJobCommand(2, JobCommand::kStart), InvalidOperationException);
  EXPECT_THROW(auto_server.SendJobCommand(1, JobCommand::kTerminate), InvalidOperationException);
}
