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

#include <sup/oac-tree-server/base/output_entry_helper.h>
#include <sup/oac-tree-server/base/output_entry_types.h>
#include <sup/oac-tree-server/base/oac_tree_protocol.h>

#include <sup/oac-tree/constants.h>

#include <gtest/gtest.h>

using namespace sup::oac_tree_server;

class OutputEntriesTest : public ::testing::Test
{
protected:
  OutputEntriesTest() = default;
  virtual ~OutputEntriesTest() = default;
};

TEST_F(OutputEntriesTest, LogEntrySerialization)
{
  LogEntry original{ 42u, 1729, "hello"};
  auto av = EncodeLogEntry(original);
  EXPECT_TRUE(ValidateLogEntryAnyValue(av));
  auto [decoded, log_entry] = DecodeLogEntry(av);
  ASSERT_TRUE(decoded);
  EXPECT_EQ(log_entry, original);
  LogEntry diff_index{ 43u, 1729, "hello"};
  EXPECT_NE(original, diff_index);
  LogEntry diff_severity{ 42u, 42, "hello"};
  EXPECT_NE(original, diff_severity);
  LogEntry diff_message{ 42u, 1729, "world"};
  EXPECT_NE(original, diff_message);
}

TEST_F(OutputEntriesTest, MessageEntrySerialization)
{
  MessageEntry original{ 42u, "hello"};
  auto av = EncodeMessageEntry(original);
  EXPECT_TRUE(ValidateMessageEntryAnyValue(av));
  auto [decoded, msg_entry] = DecodeMessageEntry(av);
  ASSERT_TRUE(decoded);
  EXPECT_EQ(msg_entry, original);
  MessageEntry fake{ 42u, "world"};
  EXPECT_NE(original, fake);
}

TEST_F(OutputEntriesTest, OutputValueEntrySerialization)
{
  OutputValueEntry original{ 42u, "hello", { sup::dto::BooleanType, true }};
  auto av = EncodeOutputValueEntry(original);
  EXPECT_TRUE(ValidateOutputValueEntryAnyValue(av));
  auto [decoded, out_entry] = DecodeOutputValueEntry(av);
  ASSERT_TRUE(decoded);
  EXPECT_EQ(out_entry, original);
  OutputValueEntry fake{ 42u, "hello", { sup::dto::BooleanType, false }};
  EXPECT_NE(original, fake);
}

TEST_F(OutputEntriesTest, LogEntryInvalidEncoding)
{
  const auto valid = EncodeLogEntry({ 42u, 1729, "hello" });
  const sup::dto::AnyValue empty{};
  EXPECT_FALSE(ValidateLogEntryAnyValue(empty));
  EXPECT_FALSE(DecodeLogEntry(empty).first);

  auto bad_index = valid;
  bad_index[sup::oac_tree::Constants::kIndexField] = sup::dto::AnyValue{sup::dto::StringType, "x"};
  EXPECT_FALSE(ValidateLogEntryAnyValue(bad_index));

  auto bad_severity = valid;
  bad_severity[kSeverityField] = sup::dto::AnyValue{sup::dto::StringType, "x"};
  EXPECT_FALSE(ValidateLogEntryAnyValue(bad_severity));

  auto bad_message = valid;
  bad_message[kMessageField] = sup::dto::AnyValue{sup::dto::SignedInteger32Type, 1};
  EXPECT_FALSE(ValidateLogEntryAnyValue(bad_message));
}

TEST_F(OutputEntriesTest, MessageEntryInvalidEncoding)
{
  const auto valid = EncodeMessageEntry({ 42u, "hello" });
  const sup::dto::AnyValue empty{};
  EXPECT_FALSE(ValidateMessageEntryAnyValue(empty));
  EXPECT_FALSE(DecodeMessageEntry(empty).first);

  auto bad_index = valid;
  bad_index[sup::oac_tree::Constants::kIndexField] = sup::dto::AnyValue{sup::dto::StringType, "x"};
  EXPECT_FALSE(ValidateMessageEntryAnyValue(bad_index));

  auto bad_message = valid;
  bad_message[kMessageField] = sup::dto::AnyValue{sup::dto::SignedInteger32Type, 1};
  EXPECT_FALSE(ValidateMessageEntryAnyValue(bad_message));
}

TEST_F(OutputEntriesTest, OutputValueEntryInvalidEncoding)
{
  const auto valid = EncodeOutputValueEntry({ 42u, "descr", sup::dto::AnyValue{sup::dto::SignedInteger32Type, 1} });
  const sup::dto::AnyValue empty{};
  EXPECT_FALSE(ValidateOutputValueEntryAnyValue(empty));
  EXPECT_FALSE(DecodeOutputValueEntry(empty).first);

  auto bad_index = valid;
  bad_index[sup::oac_tree::Constants::kIndexField] = sup::dto::AnyValue{sup::dto::StringType, "x"};
  EXPECT_FALSE(ValidateOutputValueEntryAnyValue(bad_index));

  auto bad_description = valid;
  bad_description[kDescriptionField] = sup::dto::AnyValue{sup::dto::SignedInteger32Type, 1};
  EXPECT_FALSE(ValidateOutputValueEntryAnyValue(bad_description));

  // Missing value field
  const sup::dto::AnyValue no_value = {{
    { sup::oac_tree::Constants::kIndexField, sup::dto::uint64{1} },
    { kDescriptionField, "descr" }
  }};
  EXPECT_FALSE(ValidateOutputValueEntryAnyValue(no_value));
}
