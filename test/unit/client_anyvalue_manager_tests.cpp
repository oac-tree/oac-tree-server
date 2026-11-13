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

#include <sup/oac-tree-server/base/client_anyvalue_manager.h>
#include <sup/oac-tree-server/base/oac_tree_protocol.h>

#include <gtest/gtest.h>

using namespace sup::oac_tree_server;

using ::testing::_;
using ::testing::InSequence;

class ClientAnyValueManagerTests : public ::testing::Test
{
protected:
  ClientAnyValueManagerTests() = default;
  virtual ~ClientAnyValueManagerTests() = default;

  using StrictMockJobInfoIO = ::testing::StrictMock<UnitTestHelper::MockJobInfoIO>;
  StrictMockJobInfoIO m_test_job_info_io;
};

TEST_F(ClientAnyValueManagerTests, Construction)
{
  ClientAnyValueManager client_av_mgr{m_test_job_info_io};
  {
    // Set Expectations on mock IJobInfoIO calls
    {
      InSequence seq;
      EXPECT_CALL(m_test_job_info_io, JobStateUpdated(sup::oac_tree::JobState::kInitial));
      EXPECT_CALL(m_test_job_info_io, JobStateUpdated(sup::oac_tree::JobState::kRunning));
    }
    // Add only job state anyvalue
    IAnyValueIO::NameAnyValueSet value_set;
    std::string val_name = "prefix:" + kJobStateId;
    value_set.emplace_back(val_name, kJobStateAnyValue);
    client_av_mgr.AddAnyValues(value_set);

    // Update job state anyvalue
    auto new_job_state = kJobStateAnyValue;
    new_job_state[kJobStateField] = static_cast<sup::dto::uint32>(sup::oac_tree::JobState::kRunning);
    client_av_mgr.UpdateAnyValue(val_name, new_job_state);
  }
}

TEST_F(ClientAnyValueManagerTests, DuplicateAndUnknownNames)
{
  ClientAnyValueManager client_av_mgr{m_test_job_info_io};
  const std::string val_name = "prefix:" + kJobStateId;
  IAnyValueIO::NameAnyValueSet value_set;
  value_set.emplace_back(val_name, kJobStateAnyValue);

  EXPECT_CALL(m_test_job_info_io, JobStateUpdated(sup::oac_tree::JobState::kInitial));
  EXPECT_TRUE(client_av_mgr.AddAnyValues(value_set));
  // Adding the same name again is rejected
  EXPECT_FALSE(client_av_mgr.AddAnyValues(value_set));
  // Updating a name that was never added is rejected
  EXPECT_FALSE(client_av_mgr.UpdateAnyValue("prefix:unknown", kJobStateAnyValue));
}

TEST_F(ClientAnyValueManagerTests, UnrecognizedValueNameIsIgnored)
{
  ClientAnyValueManager client_av_mgr{m_test_job_info_io};
  // Strict mock: no job info IO call is expected for a name of unknown type
  IAnyValueIO::NameAnyValueSet value_set;
  value_set.emplace_back("prefix:not-a-known-value", kJobStateAnyValue);
  EXPECT_TRUE(client_av_mgr.AddAnyValues(value_set));
  EXPECT_TRUE(client_av_mgr.UpdateAnyValue("prefix:not-a-known-value", kJobStateAnyValue));
}

TEST_F(ClientAnyValueManagerTests, JobStateWithWrongTypeIsIgnored)
{
  ClientAnyValueManager client_av_mgr{m_test_job_info_io};
  IAnyValueIO::NameAnyValueSet value_set;
  const std::string val_name = "prefix:" + kJobStateId;
  value_set.emplace_back(val_name, sup::dto::AnyValue{sup::dto::SignedInteger32Type, 1});
  // Strict mock: invalid job state value must not reach the job info IO
  EXPECT_TRUE(client_av_mgr.AddAnyValues(value_set));
}

TEST_F(ClientAnyValueManagerTests, InvalidUserInput)
{
  ClientAnyValueManager client_av_mgr{m_test_job_info_io};
  using sup::oac_tree::InputRequestType;
  using sup::oac_tree::UserInputRequest;
  // Well-typed request type with malformed content
  for (auto type : {InputRequestType::kUserValue, InputRequestType::kUserChoice,
                    InputRequestType::kInvalid})
  {
    UserInputRequest request{type, {}, {}};
    auto reply = client_av_mgr.GetUserInput("input_server", 1u, request);
    EXPECT_EQ(reply, sup::oac_tree::kInvalidUserInputReply);
  }
}

TEST_F(ClientAnyValueManagerTests, InterruptAndInputHandler)
{
  ClientAnyValueManager client_av_mgr{m_test_job_info_io};
  EXPECT_TRUE(client_av_mgr.AddInputHandler("input_server"));
  EXPECT_CALL(m_test_job_info_io, Interrupt(42u));
  client_av_mgr.Interrupt("input_server", 42u);
}
