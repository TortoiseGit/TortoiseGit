// TortoiseGit - a Windows shell extension for easy version control

// Copyright (C) 2026 - TortoiseGit

// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software Foundation,
// 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
//

#pragma once
#include <ostream>
#include "Git.h"

namespace ATL
{
	inline std::ostream& operator<<(std::ostream& os, const CString& str)
	{
		return os << CUnicodeUtils::GetUTF8(str);
	}
}

inline ::testing::AssertionResult GitRunOk(const char* /*gitExpr*/, const char* cmdExpr, const char* /*outputExpr*/, const char* /*expectEmptyOutputExpr*/, CGit& git, const CString& cmd, CString* output, const bool expectEmptyOutput)
{
	CString sstdout, sstderr;
	const auto status = git.Run(cmd, output ? output : &sstdout, &sstderr, CP_UTF8);
	if (status == 0 && (!expectEmptyOutput || sstderr.IsEmpty()))
		return ::testing::AssertionSuccess();

	return ::testing::AssertionFailure()
		<< "Run(...) did not produce expected result:"
		<< "\nExit code: " << status
		<< "\nVerbatim command: " << cmdExpr
		<< "\nExecuted command: " << static_cast<LPCWSTR>(cmd)
		<< "\nOutput: \"" << static_cast<LPCWSTR>(output ? *output : sstdout) << "\""
		<< "\nStdErr: \"" << static_cast<LPCWSTR>(sstderr) << "\"";
}
#define EXPECT_GIT_RUN_OK(GITOBJ, CMD, OUTPUT) if ((OUTPUT) && !(OUTPUT)->IsEmpty()) { ADD_FAILURE_AT(__FILE__, __LINE__) << #OUTPUT " is not empty"; } EXPECT_PRED_FORMAT4(GitRunOk, GITOBJ, CMD, OUTPUT, false)
#define ASSERT_GIT_RUN_OK(GITOBJ, CMD, OUTPUT) if ((OUTPUT) && !(OUTPUT)->IsEmpty()) { ADD_FAILURE_AT(__FILE__, __LINE__) << #OUTPUT " is not empty"; } ASSERT_PRED_FORMAT4(GitRunOk, GITOBJ, CMD, OUTPUT, false)
#define EXPECT_GIT_RUN_OK_NO_OUTPUTCHECK(GITOBJ, CMD) EXPECT_PRED_FORMAT4(GitRunOk, GITOBJ, CMD, nullptr, false)
#define EXPECT_GIT_RUN_OK_EMPTY(GITOBJ, CMD) EXPECT_PRED_FORMAT4(GitRunOk, GITOBJ, CMD, nullptr, true)
#define ASSERT_GIT_RUN_OK_EMPTY(GITOBJ, CMD) ASSERT_PRED_FORMAT4(GitRunOk, GITOBJ, CMD, nullptr, true)

inline ::testing::AssertionResult GitRunFail(const char* /*gitExpr*/, const char* cmdExpr, const char* /*expectedStatusCodeExpr*/, CGit& git, const CString& cmd, const int expectedStatusCode)
{
	ASSERT(expectedStatusCode != 0);
	CString sstdout, sstderr;
	const auto status = git.Run(cmd, &sstdout, &sstderr, CP_UTF8);
	if (status == expectedStatusCode && !(sstderr.IsEmpty() && sstdout.IsEmpty()))
		return ::testing::AssertionSuccess();

	return ::testing::AssertionFailure()
		<< "Run(...) did not produce expected result:"
		<< "\nExpected exit code: " << expectedStatusCode
		<< "\nActual exit code:   " << status
		<< "\nVerbatim command: " << cmdExpr
		<< "\nExecuted command: " << static_cast<LPCWSTR>(cmd)
		<< "\nOutput: \"" << static_cast<LPCWSTR>(sstdout) << "\""
		<< "\nStdErr: \"" << static_cast<LPCWSTR>(sstderr) << "\"";
}
#define EXPECT_GIT_RUN_FAIL(STATUSCODE, GITOBJ, CMD) EXPECT_PRED_FORMAT3(GitRunFail, GITOBJ, CMD, STATUSCODE)
