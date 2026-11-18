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

#include <sup/oac-tree-server/websocket/ws_message.h>

#include <sup/oac-tree/instruction_map.h>
#include <sup/oac-tree/job_info_utils.h>
#include <sup/oac-tree/sequence_parser.h>

#include "unit_test_helper.h"

#include <rapidjson/document.h>

#include <gtest/gtest.h>

using namespace sup::oac_tree_server;

namespace
{

rapidjson::Document ParseJson(const std::string& json)
{
  rapidjson::Document doc;
  doc.Parse<rapidjson::kParseFullPrecisionFlag>(json.c_str());
  return doc;
}

sup::oac_tree::JobInfo BuildTestJobInfo()
{
  const auto procedure_string = sup::oac_tree_server::UnitTestHelper::CreateProcedureString(
      kWorkspaceSequenceBody);
  auto proc = sup::oac_tree::ParseProcedureString(procedure_string);
  EXPECT_NE(proc.get(), nullptr);
  auto root = proc->RootInstruction();
  sup::oac_tree::InstructionMap instr_map{root};
  return sup::oac_tree::utils::CreateJobInfo(*proc, instr_map);
}

}  // namespace

TEST(WsCreateJSONMessageTest, CreateJobStateUpdateMessage)
{
  auto json = CreateJobStateUpdateMessage(sup::oac_tree::JobState::kFailed);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.IsObject());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kUpdate));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kState));
  EXPECT_EQ(doc[ws_message_json_keys::kUpdate].GetUint(),
            static_cast<sup::dto::uint32>(UpdateMessageType::kJobState));
  EXPECT_EQ(doc[ws_message_json_keys::kState].GetUint(),
            static_cast<sup::dto::uint32>(sup::oac_tree::JobState::kFailed));
}

TEST(WsCreateJSONMessageTest, CreateBreakpointInstructionUpdateMessage)
{
  auto json = CreateBreakpointInstructionUpdateMessage(42u);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kUpdate));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kId));
  EXPECT_EQ(doc[ws_message_json_keys::kUpdate].GetUint(),
            static_cast<sup::dto::uint32>(UpdateMessageType::kBreakPoint));
  EXPECT_EQ(doc[ws_message_json_keys::kId].GetUint(), 42u);
}

TEST(WsCreateJSONMessageTest, CreateInstructionStateUpdateMessage)
{
  sup::oac_tree::InstructionState state{true, sup::oac_tree::ExecutionStatus::SUCCESS};
  auto json = CreateInstructionStateUpdateMessage(8u, state);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kUpdate));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kId));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kBreakpoint));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kState));
  EXPECT_EQ(doc[ws_message_json_keys::kUpdate].GetUint(),
            static_cast<sup::dto::uint32>(UpdateMessageType::kInstructionState));
  EXPECT_EQ(doc[ws_message_json_keys::kId].GetUint(), 8u);
  EXPECT_TRUE(doc[ws_message_json_keys::kBreakpoint].GetBool());
  EXPECT_EQ(doc[ws_message_json_keys::kState].GetUint(),
            static_cast<sup::dto::uint32>(sup::oac_tree::ExecutionStatus::SUCCESS));
}

TEST(WsCreateJSONMessageTest, CreateVariableStateUpdateMessage)
{
  const sup::dto::AnyValue value{sup::dto::Float64Type, 6.5};
  auto json = CreateVariableStateUpdateMessage(7u, true, value);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kUpdate));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kId));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kConnected));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kValue));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kType));
  EXPECT_EQ(doc[ws_message_json_keys::kUpdate].GetUint(),
            static_cast<sup::dto::uint32>(UpdateMessageType::kVariableState));
  EXPECT_EQ(doc[ws_message_json_keys::kId].GetUint(), 7u);
  EXPECT_TRUE(doc[ws_message_json_keys::kConnected].GetBool());
}

TEST(WsCreateJSONMessageTest, CreatePutValueUpdateMessage)
{
  const sup::dto::AnyValue value{sup::dto::BooleanType, true};
  auto json = CreatePutValueUpdateMessage("desc", value);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kUpdate));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kDescription));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kValue));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kType));
  EXPECT_EQ(doc[ws_message_json_keys::kUpdate].GetUint(),
            static_cast<sup::dto::uint32>(UpdateMessageType::kPutValue));
  EXPECT_STREQ(doc[ws_message_json_keys::kDescription].GetString(), "desc");
}

TEST(WsCreateJSONMessageTest, CreateTextMessageUpdateMessage)
{
  auto json = CreateTextMessageUpdateMessage("hello");
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kUpdate));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kMessage));
  EXPECT_EQ(doc[ws_message_json_keys::kUpdate].GetUint(),
            static_cast<sup::dto::uint32>(UpdateMessageType::kMessage));
  EXPECT_STREQ(doc[ws_message_json_keys::kMessage].GetString(), "hello");
}

TEST(WsCreateJSONMessageTest, CreateLogUpdateMessage)
{
  auto json = CreateLogUpdateMessage(5, "warn");
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kUpdate));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kSeverity));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kMessage));
  EXPECT_EQ(doc[ws_message_json_keys::kUpdate].GetUint(),
            static_cast<sup::dto::uint32>(UpdateMessageType::kLog));
  EXPECT_EQ(doc[ws_message_json_keys::kSeverity].GetInt(), 5);
  EXPECT_STREQ(doc[ws_message_json_keys::kMessage].GetString(), "warn");
}

TEST(WsCreateJSONMessageTest, CreateGetUserValueUpdateMessage)
{
  const sup::dto::AnyValue value{sup::dto::SignedInteger32Type, 5};
  auto json = CreateGetUserValueUpdateMessage(33u, "Please provide your name", value);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kUpdate));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kRequestId));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kDescription));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kValue));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kType));
  EXPECT_EQ(doc[ws_message_json_keys::kUpdate].GetUint(),
            static_cast<sup::dto::uint32>(UpdateMessageType::kGetUserValue));
  EXPECT_EQ(doc[ws_message_json_keys::kRequestId].GetUint64(), 33u);
  EXPECT_STREQ(doc[ws_message_json_keys::kDescription].GetString(), "Please provide your name");
}

TEST(WsCreateJSONMessageTest, CreateGetUserChoiceUpdateMessage)
{
  const std::vector<std::string> choices{"normal", "degraded", "fault"};
  const sup::dto::AnyValue metadata{sup::dto::BooleanType, true};
  auto json = CreateGetUserChoiceUpdateMessage(34u, choices, metadata);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kUpdate));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kRequestId));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kChoices));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kValue));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kType));
  EXPECT_EQ(doc[ws_message_json_keys::kUpdate].GetUint(),
            static_cast<sup::dto::uint32>(UpdateMessageType::kGetUserChoice));
  EXPECT_EQ(doc[ws_message_json_keys::kRequestId].GetUint64(), 34u);
  const auto& choices_array = doc[ws_message_json_keys::kChoices];
  ASSERT_TRUE(choices_array.IsArray());
  ASSERT_EQ(choices_array.Size(), 3u);
  EXPECT_STREQ(choices_array[0].GetString(), "normal");
  EXPECT_STREQ(choices_array[1].GetString(), "degraded");
  EXPECT_STREQ(choices_array[2].GetString(), "fault");
}

TEST(WsCreateJSONMessageTest, CreateUserInputCancelledMessage)
{
  auto json = CreateUserInputCancelledMessage(34u);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kUpdate));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kRequestId));
  EXPECT_EQ(doc[ws_message_json_keys::kUpdate].GetUint(),
            static_cast<sup::dto::uint32>(UpdateMessageType::kUserInputCancelled));
  EXPECT_EQ(doc[ws_message_json_keys::kRequestId].GetUint64(), 34u);
}

TEST(WsCreateJSONMessageTest, CreateJobSnapshotMessage)
{
  JobSnapshot snapshot{};
  snapshot.job_state = sup::oac_tree::JobState::kRunning;
  snapshot.current_breakpoint = 8u;
  snapshot.instructions.push_back(InstructionStateEntry{
      0u, sup::oac_tree::InstructionState{false, sup::oac_tree::ExecutionStatus::NOT_STARTED}});
  snapshot.instructions.push_back(InstructionStateEntry{
      1u, sup::oac_tree::InstructionState{true, sup::oac_tree::ExecutionStatus::SUCCESS}});
  const sup::dto::AnyValue var_value{sup::dto::Float64Type, 6.5};
  snapshot.variables.push_back(VariableStateEntry{0u, true, var_value});
  snapshot.variables.push_back(VariableStateEntry{1u, false, sup::dto::AnyValue{}});

  auto json = CreateJobSnapshotMessage(snapshot);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.IsObject());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kUpdate));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kState));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kId));
  EXPECT_EQ(doc[ws_message_json_keys::kUpdate].GetUint(),
            static_cast<sup::dto::uint32>(UpdateMessageType::kJobSnapshot));
  EXPECT_EQ(doc[ws_message_json_keys::kState].GetUint(),
            static_cast<sup::dto::uint32>(sup::oac_tree::JobState::kRunning));
  EXPECT_EQ(doc[ws_message_json_keys::kId].GetUint(), 8u);

  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kInstructions));
  ASSERT_TRUE(doc[ws_message_json_keys::kInstructions].IsArray());
  ASSERT_EQ(doc[ws_message_json_keys::kInstructions].Size(), 2u);
  const auto& instr1 = doc[ws_message_json_keys::kInstructions][1];
  EXPECT_EQ(instr1[ws_message_json_keys::kId].GetUint(), 1u);
  EXPECT_TRUE(instr1[ws_message_json_keys::kBreakpoint].GetBool());
  EXPECT_EQ(instr1[ws_message_json_keys::kState].GetUint(),
            static_cast<sup::dto::uint32>(sup::oac_tree::ExecutionStatus::SUCCESS));

  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kVariables));
  ASSERT_TRUE(doc[ws_message_json_keys::kVariables].IsArray());
  ASSERT_EQ(doc[ws_message_json_keys::kVariables].Size(), 2u);
  const auto& var0 = doc[ws_message_json_keys::kVariables][0];
  EXPECT_EQ(var0[ws_message_json_keys::kId].GetUint(), 0u);
  EXPECT_TRUE(var0[ws_message_json_keys::kConnected].GetBool());
  EXPECT_TRUE(var0[ws_message_json_keys::kValue].IsString());
  EXPECT_TRUE(var0[ws_message_json_keys::kType].IsString());
}

TEST(WsCreateJSONMessageTest, CreateGetUserValueReplyMessage)
{
  const sup::dto::AnyValue value{sup::dto::SignedInteger32Type, 7};
  auto json = CreateGetUserValueReplyMessage(33u, true, value);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kUpdate));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kRequestId));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kOk));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kValue));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kType));
  EXPECT_EQ(doc[ws_message_json_keys::kUpdate].GetUint(),
            static_cast<sup::dto::uint32>(UpdateMessageType::kGetUserValue));
  EXPECT_EQ(doc[ws_message_json_keys::kRequestId].GetUint64(), 33u);
  EXPECT_TRUE(doc[ws_message_json_keys::kOk].GetBool());
}

TEST(WsCreateJSONMessageTest, CreateGetUserChoiceReplyMessage)
{
  auto json = CreateGetUserChoiceReplyMessage(34u, 1);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kUpdate));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kRequestId));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kChoice));
  EXPECT_EQ(doc[ws_message_json_keys::kUpdate].GetUint(),
            static_cast<sup::dto::uint32>(UpdateMessageType::kGetUserChoice));
  EXPECT_EQ(doc[ws_message_json_keys::kRequestId].GetUint64(), 34u);
  EXPECT_EQ(doc[ws_message_json_keys::kChoice].GetInt(), 1);
}

TEST(WsCreateJSONMessageTest, CreateGetNumberOfJobsRequestMessage)
{
  auto json = CreateGetNumberOfJobsRequestMessage(42u);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kRequest));
  EXPECT_EQ(doc[ws_message_json_keys::kRequest].GetUint(),
            static_cast<sup::dto::uint32>(ClientMessageType::kGetNumberOfJobs));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kRequestId));
  EXPECT_EQ(doc[ws_message_json_keys::kRequestId].GetUint64(), 42u);
}

TEST(WsCreateJSONMessageTest, CreateGetJobInfoRequestMessage)
{
  auto json = CreateGetJobInfoRequestMessage(42u, 3u);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kRequest));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kRequestId));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kJobIndex));
  EXPECT_EQ(doc[ws_message_json_keys::kRequest].GetUint(),
            static_cast<sup::dto::uint32>(ClientMessageType::kGetJobInfo));
  EXPECT_EQ(doc[ws_message_json_keys::kRequestId].GetUint64(), 42u);
  EXPECT_EQ(doc[ws_message_json_keys::kJobIndex].GetUint(), 3u);
}

TEST(WsCreateJSONMessageTest, CreateEditBreakpointRequestMessage)
{
  auto json = CreateEditBreakpointRequestMessage(2u, 9u, true);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kRequest));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kJobIndex));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kInstructionId));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kActive));
  EXPECT_EQ(doc[ws_message_json_keys::kRequest].GetUint(),
            static_cast<sup::dto::uint32>(ClientMessageType::kEditBreakPoint));
  EXPECT_EQ(doc[ws_message_json_keys::kJobIndex].GetUint(), 2u);
  EXPECT_EQ(doc[ws_message_json_keys::kInstructionId].GetUint(), 9u);
  EXPECT_TRUE(doc[ws_message_json_keys::kActive].GetBool());
}

TEST(WsCreateJSONMessageTest, CreateSendJobCommandRequestMessage)
{
  auto json = CreateSendJobCommandRequestMessage(1u, sup::oac_tree::JobCommand::kPause);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kRequest));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kJobIndex));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kCommand));
  EXPECT_EQ(doc[ws_message_json_keys::kRequest].GetUint(),
            static_cast<sup::dto::uint32>(ClientMessageType::kSendCommand));
  EXPECT_EQ(doc[ws_message_json_keys::kJobIndex].GetUint(), 1u);
  EXPECT_EQ(doc[ws_message_json_keys::kCommand].GetUint(),
            static_cast<sup::dto::uint32>(sup::oac_tree::JobCommand::kPause));
}

TEST(WsCreateJSONMessageTest, CreateGetNumberOfJobsReplyMessage)
{
  auto json = CreateGetNumberOfJobsReplyMessage(42u, 11u);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kRequest));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kRequestId));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kNumberOfJobs));
  EXPECT_EQ(doc[ws_message_json_keys::kRequest].GetUint(),
            static_cast<sup::dto::uint32>(ClientMessageType::kGetNumberOfJobs));
  EXPECT_EQ(doc[ws_message_json_keys::kRequestId].GetUint64(), 42u);
  EXPECT_EQ(doc[ws_message_json_keys::kNumberOfJobs].GetUint(), 11u);
}

TEST(WsCreateJSONMessageTest, CreateGetJobInfoReplyMessage)
{
  const auto job_info = BuildTestJobInfo();
  auto json = CreateGetJobInfoReplyMessage(42u, 5u, job_info);
  auto doc = ParseJson(json);

  ASSERT_FALSE(doc.HasParseError());
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kRequest));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kRequestId));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kJobIndex));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kValue));
  ASSERT_TRUE(doc.HasMember(ws_message_json_keys::kType));
  EXPECT_EQ(doc[ws_message_json_keys::kRequest].GetUint(),
            static_cast<sup::dto::uint32>(ClientMessageType::kGetJobInfo));
  EXPECT_EQ(doc[ws_message_json_keys::kRequestId].GetUint64(), 42u);
}
