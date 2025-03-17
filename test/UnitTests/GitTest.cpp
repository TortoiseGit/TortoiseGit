// TortoiseGit - a Windows shell extension for easy version control

// Copyright (C) 2015-2021, 2023, 2025-2026 - TortoiseGit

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

#include "stdafx.h"
#include "Git.h"
#include "StringUtils.h"
#include "RepositoryFixtures.h"
#include "gtest_helper.h"
#include "GitTestHashMapping.h"

class CBasicGitWithTestReftableRepoFixture : public CBasicGitWithTestRepoFixture
{
public:
	CBasicGitWithTestReftableRepoFixture() : CBasicGitWithTestRepoFixture(L"git-repo1.reftable") {};
};

class CBasicGitWithTestSHA256RepoFixture : public CBasicGitWithTestRepoFixture
{
public:
	CBasicGitWithTestSHA256RepoFixture() : CBasicGitWithTestRepoFixture(L"git-repo1.sha256") {};
};

// For performance reason, turn LIBGIT off by default,
INSTANTIATE_TEST_SUITE_P(CGit, CBasicGitWithEmptyRepositoryFixture, testing::Values(GIT_CLI, /*LIBGIT,*/ LIBGIT2, LIBGIT2_ALL), GitBackendName);
INSTANTIATE_TEST_SUITE_P(CGit, CBasicGitWithEmptyBareRepositoryFixture, testing::Values(GIT_CLI, /*LIBGIT,*/ LIBGIT2, LIBGIT2_ALL), GitBackendName);
INSTANTIATE_TEST_SUITE_P(CGit, CBasicGitWithTestRepoFixture, testing::Values(GIT_CLI, LIBGIT, LIBGIT2, LIBGIT2_ALL), GitBackendName);
INSTANTIATE_TEST_SUITE_P(CGit, CBasicGitWithTestRepoBareFixture, testing::Values(GIT_CLI, LIBGIT, LIBGIT2, LIBGIT2_ALL), GitBackendName);
INSTANTIATE_TEST_SUITE_P(CGit, CBasicGitWithSubmoduleRepositoryFixture, testing::Values(GIT_CLI, /*LIBGIT,*/ LIBGIT2, LIBGIT2_ALL), GitBackendName);
INSTANTIATE_TEST_SUITE_P(CGit, CBasicGitWithTestReftableRepoFixture, testing::Values(GIT_CLI, LIBGIT, LIBGIT2, LIBGIT2_ALL), GitBackendName);
INSTANTIATE_TEST_SUITE_P(CGit, CBasicGitWithEmptySHA256RepositoryFixture, testing::Values(LIBGIT2_ALL), GitBackendName);
INSTANTIATE_TEST_SUITE_P(CGit, CBasicGitWithTestSHA256RepoFixture, testing::Values(GIT_CLI, LIBGIT, LIBGIT2, LIBGIT2_ALL), GitBackendName);

TEST(CGit, RunSet)
{
	CString output;
	CGit cgit;
	ASSERT_GIT_RUN_OK(cgit, L"cmd /c set", &output);
	ASSERT_FALSE(output.IsEmpty());
	ASSERT_TRUE(output.Find(L"windir")); // should be there on any MS OS ;)
}

TEST(CGit, RunGit)
{
	CString output;
	CGit cgit;
	ASSERT_GIT_RUN_OK(cgit, L"git.exe --version", &output);
	ASSERT_FALSE(output.IsEmpty());
}

TEST(CGit, RunGit_BashPipe)
{
	CString tmpfile = GetTempFile();
	ASSERT_STRNE(L"", tmpfile);
	tmpfile.Replace(L'\\', L'/');
	ASSERT_TRUE(CStringUtils::WriteStringToTextFile(tmpfile, L"testing piping..."));
	SCOPE_EXIT{ ::DeleteFile(tmpfile); };
	CString pipefile = GetTempFile();
	ASSERT_STRNE(L"", tmpfile);
	pipefile.Replace(L'\\', L'/');
	CString pipecmd;
	pipecmd.Format(L"cat < %s", static_cast<LPCTSTR>(tmpfile));
	ASSERT_TRUE(CStringUtils::WriteStringToTextFile(pipefile, pipecmd));
	SCOPE_EXIT{ ::DeleteFile(pipefile); };
	CString output;
	CGit cgit;
	ASSERT_GIT_RUN_OK(cgit, L"bash.exe " + pipefile, &output);
	ASSERT_STREQ(L"testing piping...", output);
}

TEST(CGit, RunGit_Error)
{
	CAutoTempDir tempdir;
	CGit cgit;
	cgit.m_CurrentDir = tempdir.GetTempDir();

	CString output;
	EXPECT_NE(0, cgit.Run(L"git-not-found.exe", &output, CP_UTF8)); // Git for Windows returns 2, cygwin-hack returns 127
	//EXPECT_STREQ(L"", output); with cygwin-hack we get an error message from sh.exe

	output.Empty();
	EXPECT_EQ(128, cgit.Run(L"git.exe add file.txt", &output, CP_UTF8));
	EXPECT_TRUE(CStringUtils::StartsWithI(output, L"fatal: not a git repository (or any")) << output;

	output.Empty();
	CString error;
	EXPECT_EQ(128, cgit.Run(L"git.exe add file.txt", &output, &error, CP_UTF8));
	EXPECT_STREQ(L"", output);
	EXPECT_TRUE(CStringUtils::StartsWithI(error, L"fatal: not a git repository (or any")) << error;
}

TEST_P(CBasicGitWithTestRepoBareFixture, RunGit_AbsolutePath)
{
	CAutoTempDir tempdir;

	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe archive -o " + CGit::QuoteParameter(tempdir.GetTempDir() + L"\\export.zip") + L" HEAD");

	EXPECT_TRUE(PathFileExists(tempdir.GetTempDir() + L"\\export.zip"));
}

TEST(CGit, RunLogFile)
{
	CAutoTempDir tempdir;
	CString tmpfile = tempdir.GetTempDir() + L"\\output.txt";
	CString error;
	CGit cgit;
	ASSERT_EQ(0, cgit.RunLogFile(L"git.exe --version", tmpfile, &error));
	EXPECT_STREQ(L"", error);
	CString fileContents;
	EXPECT_EQ(true, CStringUtils::ReadStringFromTextFile(tmpfile, fileContents));
	EXPECT_TRUE(CStringUtils::StartsWith(fileContents, L"git version "));
}

TEST(CGit, RunLogFile_Set)
{
	CAutoTempDir tempdir;
	CString tmpfile = tempdir.GetTempDir() + L"\\output.txt";
	CString error;
	CGit cgit;
	ASSERT_EQ(0, cgit.RunLogFile(L"cmd /c set", tmpfile, &error));
	EXPECT_STREQ(L"", error);
	CString fileContents;
	EXPECT_EQ(true, CStringUtils::ReadStringFromTextFile(tmpfile, fileContents));
	EXPECT_TRUE(fileContents.Find(L"windir")); // should be there on any MS OS ;)
}

TEST(CGit, RunLogFile_Error)
{
	CAutoTempDir tempdir;
	CString tmpfile = tempdir.GetTempDir() + L"\\output.txt";
	CString error;
	CGit cgit;
	cgit.m_CurrentDir = tempdir.GetTempDir();

	EXPECT_EQ(128, cgit.RunLogFile(L"git.exe add file.txt", tmpfile, &error));
	EXPECT_TRUE(CStringUtils::StartsWithI(error, L"fatal: not a git repository (or any"));
	__int64 size = -1;
	EXPECT_EQ(0, CGit::GetFileModifyTime(tmpfile, nullptr, nullptr, &size));
	EXPECT_EQ(0, size);
}

TEST(CGit, StringAppend)
{
	CString string = L"something";
	CGit::StringAppend(string, std::string_view());
	EXPECT_STREQ(L"something", string);
	CGit::StringAppend(string, std::string_view(nullptr, 0));
	EXPECT_STREQ(L"something", string);
	constexpr char somebytes[1] = { 0 };
	CGit::StringAppend(string, somebytes, 0);
	EXPECT_STREQ(L"something", string);
	CGit::StringAppend(string, somebytes);
	EXPECT_STREQ(L"something", string);
	constexpr char moreBytesUTFEight[] = { 0x68, 0x65, 0x6C, 0x6C, '\xC3', '\xB6', 0x0A, 0x00 };
	CGit::StringAppend(string, std::string_view(moreBytesUTFEight, 3));
	EXPECT_STREQ(L"somethinghel", string);
	CGit::StringAppend(string, std::string_view(moreBytesUTFEight + 3, 1), CP_ACP);
	EXPECT_STREQ(L"somethinghell", string);
	CGit::StringAppend(string, moreBytesUTFEight);
	EXPECT_STREQ(L"somethinghellhellö\n", string);
	CGit::StringAppend(string, std::string_view(moreBytesUTFEight, sizeof(moreBytesUTFEight)));
	EXPECT_STREQ(L"somethinghellhellö\nhellö\n\0", string);
	CGit::StringAppend(string, std::string_view(moreBytesUTFEight, 3));
	EXPECT_STREQ(L"somethinghellhellö\nhellö\n\0hel", string);
	CGit::StringAppend(string, "\xf0\xa0\x9c\x8e");
	EXPECT_STREQ(L"somethinghellhellö\nhellö\n\0hel\U0002070e", string);
}

TEST(CGit, GetFileModifyTime)
{
	__int64 time = -1;
	bool isDir = false;
	__int64 size = -1;
	EXPECT_EQ(-1, CGit::GetFileModifyTime(L"does-not-exist.txt", &time, &isDir, &size));

	time = -1;
	isDir = false;
	size = -1;
	EXPECT_EQ(0, CGit::GetFileModifyTime(L"c:\\Windows", &time, &isDir, &size));
	EXPECT_TRUE(isDir);

	time = -1;
	isDir = false;
	size = -1;
	EXPECT_EQ(0, CGit::GetFileModifyTime(L"c:\\Windows\\", &time, &isDir, &size));
	EXPECT_TRUE(isDir);

	CAutoTempDir tempdir;
	CString testFile = tempdir.GetTempDir() + L"\\test.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"this is testing fileöäü."));

	time = -1;
	EXPECT_EQ(0, CGit::GetFileModifyTime(testFile, &time));
	EXPECT_NE(-1, time);

	__int64 time2 = -1;
	isDir = false;
	size = -1;
	EXPECT_EQ(0, CGit::GetFileModifyTime(testFile, &time2, &isDir, &size));
	EXPECT_EQ(time, time2);
	EXPECT_FALSE(isDir);
	EXPECT_EQ(27, size);

	Sleep(250);
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"this is testing fileöü."));
	__int64 time3 = -1;
	isDir = false;
	size = -1;
	EXPECT_EQ(0, CGit::GetFileModifyTime(testFile, &time3, &isDir, &size));
	EXPECT_NE(-1, time3);
	EXPECT_FALSE(isDir);
	EXPECT_EQ(25, size);
	EXPECT_GE(time3, time);
}

TEST(CGit, LoadTextFile)
{
	CAutoTempDir tempdir;

	CString msg = L"something--";
	EXPECT_FALSE(CGit::LoadTextFile(L"does-not-exist.txt", msg));
	EXPECT_STREQ(L"something--", msg);

	CString testFile = tempdir.GetTempDir() + L"\\test.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"this is testing fileöäü."));
	EXPECT_TRUE(CGit::LoadTextFile(testFile, msg));
	EXPECT_STREQ(L"something--this is testing fileöäü.\n", msg);

	msg.Empty();
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"this is testing\nfileöäü."));
	EXPECT_TRUE(CGit::LoadTextFile(testFile, msg));
	EXPECT_STREQ(L"this is testing\nfileöäü.\n", msg);

	msg.Empty();
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"this is\r\ntesting\nfileöäü.\r\n\r\n"));
	EXPECT_TRUE(CGit::LoadTextFile(testFile, msg));
	EXPECT_STREQ(L"this is\ntesting\nfileöäü.\n", msg);
}

TEST(CGit, IsBranchNameValid)
{
	CGit cgit;
	EXPECT_TRUE(cgit.IsBranchNameValid(L"master"));
	EXPECT_TRUE(cgit.IsBranchNameValid(L"def/master"));
	EXPECT_TRUE(cgit.IsBranchNameValid(L"mäin"));
	EXPECT_TRUE(cgit.IsBranchNameValid(L"branch_\u570B\u7ACB1d\u043A"));
	EXPECT_FALSE(cgit.IsBranchNameValid(L"HEAD"));
	EXPECT_FALSE(cgit.IsBranchNameValid(L"-test"));
	EXPECT_FALSE(cgit.IsBranchNameValid(L"jfjf>ff"));
	EXPECT_FALSE(cgit.IsBranchNameValid(L"jf ff"));
	EXPECT_FALSE(cgit.IsBranchNameValid(L"jf~ff"));
}

TEST(CGit, StripRefName)
{
	EXPECT_STREQ(L"abc", CGit::StripRefName(L"abc"));
	EXPECT_STREQ(L"bcd", CGit::StripRefName(L"refs/bcd"));
	EXPECT_STREQ(L"cde", CGit::StripRefName(L"refs/heads/cde"));

	EXPECT_STREQ(L"notes/commits", CGit::StripRefName(L"refs/notes/commits"));
	EXPECT_STREQ(L"remotes/origin/abc", CGit::StripRefName(L"refs/remotes/origin/abc"));
	EXPECT_STREQ(L"tags/abc", CGit::StripRefName(L"refs/tags/abc"));
}

TEST(CGit, CombinePath)
{
	CGit cgit;
	cgit.m_CurrentDir = L"c:\\something";
	EXPECT_STREQ(L"c:\\something", cgit.CombinePath(L""));
	EXPECT_STREQ(L"c:\\something\\file.txt", cgit.CombinePath(L"file.txt"));
	EXPECT_STREQ(L"c:\\something\\sub\\file.txt", cgit.CombinePath(L"sub\\file.txt"));
	EXPECT_STREQ(L"c:\\something\\subdir\\file2.txt", cgit.CombinePath(CTGitPath(L"subdir/file2.txt")));
}

TEST(CGit, GetShortName)
{
	CGit::REF_TYPE type = CGit::UNKNOWN;
	EXPECT_STREQ(L"master", CGit::GetShortName(L"refs/heads/master", &type));
	EXPECT_EQ(CGit::LOCAL_BRANCH, type);

	type = CGit::UNKNOWN;
	EXPECT_STREQ(L"somedir/mastr", CGit::GetShortName(L"refs/heads/somedir/mastr", &type));
	EXPECT_EQ(CGit::LOCAL_BRANCH, type);

	type = CGit::BISECT_BAD; // do not use UNKNOWN here to make sure it gets set
	EXPECT_STREQ(L"svn/something", CGit::GetShortName(L"refs/svn/something", &type));
	EXPECT_EQ(CGit::UNKNOWN, type);

	type = CGit::UNKNOWN;
	EXPECT_STREQ(L"origin/master", CGit::GetShortName(L"refs/remotes/origin/master", &type));
	EXPECT_EQ(CGit::REMOTE_BRANCH, type);

	type = CGit::UNKNOWN;
	EXPECT_STREQ(L"origin/sub/master", CGit::GetShortName(L"refs/remotes/origin/sub/master", &type));
	EXPECT_EQ(CGit::REMOTE_BRANCH, type);

	type = CGit::UNKNOWN;
	EXPECT_STREQ(L"release1", CGit::GetShortName(L"refs/tags/release1", &type));
	EXPECT_EQ(CGit::TAG, type);

	type = CGit::UNKNOWN;
	EXPECT_STREQ(L"releases/v1", CGit::GetShortName(L"refs/tags/releases/v1", &type));
	EXPECT_EQ(CGit::TAG, type);

	type = CGit::UNKNOWN;
	EXPECT_STREQ(L"release2", CGit::GetShortName(L"refs/tags/release2^{}", &type));
	EXPECT_EQ(CGit::ANNOTATED_TAG, type);

	type = CGit::UNKNOWN;
	EXPECT_STREQ(L"releases/v2", CGit::GetShortName(L"refs/tags/releases/v2^{}", &type));
	EXPECT_EQ(CGit::ANNOTATED_TAG, type);

	type = CGit::UNKNOWN;
	EXPECT_STREQ(L"stash", CGit::GetShortName(L"refs/stash", &type));
	EXPECT_EQ(CGit::STASH, type);

	type = CGit::BISECT_BAD; // do not use UNKNOWN here to make sure it gets set
	EXPECT_STREQ(L"something", CGit::GetShortName(L"refs/something", &type));
	EXPECT_EQ(CGit::UNKNOWN, type);

	type = CGit::BISECT_BAD; // do not use UNKNOWN here to make sure it gets set
	EXPECT_STREQ(L"sth", CGit::GetShortName(L"sth", &type));
	EXPECT_EQ(CGit::UNKNOWN, type);

	type = CGit::UNKNOWN;
	EXPECT_STREQ(L"good", CGit::GetShortName(L"refs/bisect/good", &type));
	EXPECT_EQ(CGit::BISECT_GOOD, type);

	type = CGit::UNKNOWN;
	EXPECT_STREQ(L"good", CGit::GetShortName(L"refs/bisect/good-5809ac97a1115a8380b1d6bb304b62cd0b0fa9bb", &type));
	EXPECT_EQ(CGit::BISECT_GOOD, type);

	type = CGit::UNKNOWN;
	EXPECT_STREQ(L"bad", CGit::GetShortName(L"refs/bisect/bad", &type));
	EXPECT_EQ(CGit::BISECT_BAD, type);

	type = CGit::UNKNOWN;
	EXPECT_STREQ(L"bad", CGit::GetShortName(L"refs/bisect/bad-5809ac97a1115a8380b1d6bb304b62cd0b0fd9bb", &type));
	EXPECT_EQ(CGit::BISECT_BAD, type);

	type = CGit::UNKNOWN;
	EXPECT_STREQ(L"ab", CGit::GetShortName(L"refs/notes/ab", &type));
	EXPECT_EQ(CGit::NOTES, type);

	type = CGit::UNKNOWN;
	EXPECT_STREQ(L"a/b", CGit::GetShortName(L"refs/notes/a/b", &type));
	EXPECT_EQ(CGit::NOTES, type);
}

TEST(CGit, GetRepository)
{
	CAutoTempDir tempdir;
	CGit cgit;
	cgit.m_CurrentDir = tempdir.GetTempDir();

	CAutoRepository repo = cgit.GetGitRepository();
	EXPECT_FALSE(repo.IsValid());

	cgit.m_CurrentDir = tempdir.GetTempDir() + L"\\aöäüb";
	ASSERT_TRUE(CreateDirectory(cgit.m_CurrentDir, nullptr));

	ASSERT_GIT_RUN_OK_EMPTY(cgit, L"git.exe init -q --object-format=sha1");

	CAutoRepository repo2 = cgit.GetGitRepository(); // this tests GetGitRepository as well as m_Git.GetGitPathStringA
	EXPECT_TRUE(repo2.IsValid());

	cgit.m_CurrentDir = tempdir.GetTempDir() + L"\\aöäüb.git";
	ASSERT_TRUE(CreateDirectory(cgit.m_CurrentDir, nullptr));

	ASSERT_GIT_RUN_OK_EMPTY(cgit, L"git.exe init -q --bare --object-format=sha1");

	CAutoRepository repo3 = cgit.GetGitRepository(); // this tests GetGitRepository as well as m_Git.GetGitPathStringA
	EXPECT_TRUE(repo3.IsValid());
}

TEST(CGit, GetRepository_SHA256)
{
	CAutoTempDir tempdir;
	CGit cgit;

	cgit.m_CurrentDir = tempdir.GetTempDir() + L"\\aöäüb";
	ASSERT_TRUE(CreateDirectory(cgit.m_CurrentDir, nullptr));

	ASSERT_GIT_RUN_OK_EMPTY(cgit, L"git.exe init -b main --object-format=sha256");

	CAutoRepository repo2 = cgit.GetGitRepository(); // this tests GetGitRepository as well as m_Git.GetGitPathStringA
	EXPECT_TRUE(repo2.IsValid());

	cgit.m_CurrentDir = tempdir.GetTempDir() + L"\\aöäüb.git";
	ASSERT_TRUE(CreateDirectory(cgit.m_CurrentDir, nullptr));

	ASSERT_GIT_RUN_OK_EMPTY(cgit, L"git.exe init -b main --bare --object-format=sha256");

	CAutoRepository repo3 = cgit.GetGitRepository(); // this tests GetGitRepository as well as m_Git.GetGitPathStringA
	EXPECT_TRUE(repo3.IsValid());
}

TEST(CGit, GetRepository_Reftable)
{
	CAutoTempDir tempdir;
	CGit cgit;

	cgit.m_CurrentDir = tempdir.GetTempDir() + L"\\aöäüb";
	ASSERT_TRUE(CreateDirectory(cgit.m_CurrentDir, nullptr));

	ASSERT_GIT_RUN_OK_EMPTY(cgit, L"git.exe init -b main --ref-format=reftable");

	CAutoRepository repo2 = cgit.GetGitRepository(); // this tests GetGitRepository as well as m_Git.GetGitPathStringA
	EXPECT_TRUE(repo2.IsValid());

	cgit.m_CurrentDir = tempdir.GetTempDir() + L"\\aöäüb.git";
	ASSERT_TRUE(CreateDirectory(cgit.m_CurrentDir, nullptr));

	ASSERT_GIT_RUN_OK_EMPTY(cgit, L"git.exe init -b main --bare --ref-format=reftable");

	CAutoRepository repo3 = cgit.GetGitRepository(); // this tests GetGitRepository as well as m_Git.GetGitPathStringA
	EXPECT_TRUE(repo3.IsValid());
}

TEST_P(CBasicGitWithEmptyRepositoryFixture, IsInitRepos_GetInitAddList)
{
	ASSERT_EXPECTED_STREQ(L"master", m_Git.GetCurrentBranch());

	CString testFile = m_Dir.GetTempDir() + L"\\test.txt";

	CTGitPathList addedFiles;

	EXPECT_TRUE(m_Git.IsInitRepos());
	EXPECT_EQ(0, m_Git.GetInitAddList(addedFiles));
	EXPECT_TRUE(addedFiles.IsEmpty());

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"this is testing file."));
	EXPECT_EQ(0, m_Git.GetInitAddList(addedFiles));
	EXPECT_TRUE(addedFiles.IsEmpty());
	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add test.txt");
	EXPECT_EQ(0, m_Git.GetInitAddList(addedFiles));
	ASSERT_EQ(1, addedFiles.GetCount());
	EXPECT_STREQ(L"test.txt", addedFiles[0].GetGitPathString());

	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe commit -m \"Add test.txt\"");

	EXPECT_FALSE(m_Git.IsInitRepos());

	ASSERT_EXPECTED_STREQ(L"master", m_Git.GetCurrentBranch());
}

static void IsInitRepos(CGit& m_Git)
{
	EXPECT_FALSE(m_Git.IsInitRepos());

	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --orphan orphanic");

	EXPECT_TRUE(m_Git.IsInitRepos());
}

TEST_P(CBasicGitWithTestRepoFixture, IsInitRepos)
{
	IsInitRepos(m_Git);
}

TEST_P(CBasicGitWithTestReftableRepoFixture, IsInitRepos)
{
	IsInitRepos(m_Git);
}

static void IsDetachedHead(CGit& m_Git)
{
	EXPECT_EXPECTED_FALSE(m_Git.IsDetachedHead());

	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q 35c91b4ae2f77f4f21a7aba56d3c473c705d89e6");
	EXPECT_EXPECTED_TRUE(m_Git.IsDetachedHead());

	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --orphan orphanic");
	EXPECT_EXPECTED_FALSE(m_Git.IsDetachedHead());
}

TEST_P(CBasicGitWithTestRepoFixture, IsDetachedHead)
{
	IsDetachedHead(m_Git);
}

TEST_P(CBasicGitWithTestReftableRepoFixture, IsDetachedHead)
{
	IsDetachedHead(m_Git);
}

TEST_P(CBasicGitWithTestRepoFixture, GetCurrentRepoHashType)
{
	EXPECT_EQ(GIT_HASH_TYPE::GIT_HASH_SHA1, m_Git.GetCurrentRepoHashType());
}

TEST_P(CBasicGitWithEmptyRepositoryFixture, GetCurrentRepoHashType)
{
	EXPECT_EQ(GIT_HASH_TYPE::GIT_HASH_SHA1, m_Git.GetCurrentRepoHashType());
}

TEST_P(CBasicGitWithTestRepoBareFixture, GetCurrentRepoHashType)
{
	EXPECT_EQ(GIT_HASH_TYPE::GIT_HASH_SHA1, m_Git.GetCurrentRepoHashType());
}

TEST_P(CBasicGitWithTestReftableRepoFixture, GetCurrentRepoHashType)
{
	EXPECT_EQ(GIT_HASH_TYPE::GIT_HASH_SHA1, m_Git.GetCurrentRepoHashType());
}

TEST_P(CBasicGitWithTestSHA256RepoFixture, GetCurrentRepoHashType)
{
	EXPECT_EQ(GIT_HASH_TYPE::GIT_HASH_SHA256, m_Git.GetCurrentRepoHashType());
}

TEST_P(CBasicGitWithTestRepoFixture, HasWorkingTreeConflicts)
{
	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");

	EXPECT_EQ(FALSE, m_Git.HasWorkingTreeConflicts());

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe merge forconflict");
	EXPECT_EQ(FALSE, m_Git.HasWorkingTreeConflicts());

	EXPECT_GIT_RUN_FAIL(1, m_Git, L"git.exe merge simple-conflict");
	EXPECT_EQ(TRUE, m_Git.HasWorkingTreeConflicts());

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q forconflict");

	EXPECT_GIT_RUN_FAIL(1, m_Git, L"git.exe merge simple-conflict");
	EXPECT_EQ(TRUE, m_Git.HasWorkingTreeConflicts());
}

static void GetCurrentBranch(CGit& m_Git)
{
	EXPECT_EXPECTED_STREQ(L"master", m_Git.GetCurrentBranch());

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q simple-conflict");
	EXPECT_EXPECTED_STREQ(L"simple-conflict", m_Git.GetCurrentBranch());

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q subdir/branch");
	EXPECT_EXPECTED_STREQ(L"subdir/branch", m_Git.GetCurrentBranch());

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q 560deea87853158b22d0c0fd73f60a458d47838a");
	EXPECT_EXPECTED_STREQ(L"", m_Git.GetCurrentBranch());

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q -b mäin 560deea87853158b22d0c0fd73f60a458d47838a");
	EXPECT_EXPECTED_STREQ(L"mäin", m_Git.GetCurrentBranch());

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --orphan orphanic");

	EXPECT_EXPECTED_STREQ(L"orphanic", m_Git.GetCurrentBranch());
}

TEST_P(CBasicGitWithTestRepoFixture, GetCurrentBranch) // TODO
{
	ASSERT_NO_FATAL_FAILURE(GetCurrentBranch(m_Git));

	ASSERT_TRUE(CStringUtils::WriteStringToTextFile(m_Git.m_CurrentDir + L"\\.git\\HEAD", L"560deea87853158b22d0c0fd73f60a458d47838a something"));
	EXPECT_EXPECTED_STREQ(L"", m_Git.GetCurrentBranch());

	ASSERT_TRUE(CStringUtils::WriteStringToTextFile(m_Git.m_CurrentDir + L"\\.git\\HEAD", L"ref: refs/remotes/origin/master"));
	EXPECT_EXPECTED_FAIL(m_Git.GetCurrentBranch());
	EXPECT_EXPECTED_FAIL(m_Git.GetCurrentBranch(true));

	ASSERT_TRUE(CStringUtils::WriteStringToTextFile(m_Git.m_CurrentDir + L"\\.git\\HEAD", L"0000100000000000000000000000000000000000b"));
	EXPECT_EXPECTED_FAIL(m_Git.GetCurrentBranch());
	EXPECT_EXPECTED_FAIL(m_Git.GetCurrentBranch(true));

	ASSERT_TRUE(CStringUtils::WriteStringToTextFile(m_Git.m_CurrentDir + L"\\.git\\refs\\heads\\.invalid", L"0000100000000000000000000000000000000000"));
	ASSERT_TRUE(CStringUtils::WriteStringToTextFile(m_Git.m_CurrentDir + L"\\.git\\HEAD", L"ref: refs/heads/.invalid"));
	EXPECT_EXPECTED_FAIL(m_Git.GetCurrentBranch());
	EXPECT_EXPECTED_FAIL(m_Git.GetCurrentBranch(true));
}

TEST_P(CBasicGitWithTestReftableRepoFixture, GetCurrentBranch)
{
	GetCurrentBranch(m_Git);
}

TEST_P(CBasicGitWithTestRepoBareFixture, GetCurrentBranch)
{
	EXPECT_EXPECTED_STREQ(L"master", m_Git.GetCurrentBranch());
}

static void IsLocalBranch(CGit& m_Git)
{
	EXPECT_TRUE(m_Git.IsLocalBranch(L"master"));
	EXPECT_TRUE(m_Git.IsLocalBranch(L"subdir/branch"));

	EXPECT_FALSE(m_Git.IsLocalBranch(L"no_branch_in_repo"));

	EXPECT_FALSE(m_Git.IsLocalBranch(L"commits")); // notes/commits

	EXPECT_FALSE(m_Git.IsLocalBranch(L"stash"));

	EXPECT_FALSE(m_Git.IsLocalBranch(L"3686b9cf74f1a4ef96d6bfe736595ef9abf0fb8d"));

	// exist tags
	EXPECT_FALSE(m_Git.IsLocalBranch(L"normal-tag"));
	EXPECT_FALSE(m_Git.IsLocalBranch(L"also-signed"));
}

TEST_P(CBasicGitWithTestRepoFixture, IsLocalBranch)
{
	IsLocalBranch(m_Git);
}

TEST_P(CBasicGitWithTestRepoBareFixture, IsLocalBranch)
{
	IsLocalBranch(m_Git);
}

static void BranchTagExists_IsBranchTagNameUnique(CGit& m_Git)
{
	EXPECT_TRUE(m_Git.BranchTagExists(L"master", true));
	EXPECT_FALSE(m_Git.BranchTagExists(L"origin/master", true));
	EXPECT_FALSE(m_Git.BranchTagExists(L"normal-tag", true));
	EXPECT_FALSE(m_Git.BranchTagExists(L"also-signed", true));
	EXPECT_FALSE(m_Git.BranchTagExists(L"wuseldusel", true));

	EXPECT_FALSE(m_Git.BranchTagExists(L"master", false));
	EXPECT_TRUE(m_Git.BranchTagExists(L"normal-tag", false));
	EXPECT_TRUE(m_Git.BranchTagExists(L"also-signed", false));
	EXPECT_FALSE(m_Git.BranchTagExists(L"wuseldusel", false));

	EXPECT_TRUE(m_Git.IsBranchTagNameUnique(L"master"));
	EXPECT_TRUE(m_Git.IsBranchTagNameUnique(L"simpleconflict"));
	EXPECT_TRUE(m_Git.IsBranchTagNameUnique(L"normal-tag"));
	EXPECT_TRUE(m_Git.IsBranchTagNameUnique(L"also-signed"));
	EXPECT_TRUE(m_Git.IsBranchTagNameUnique(L"origin/master"));

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe tag master HEAD~2");

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe branch normal-tag HEAD~2");

	EXPECT_FALSE(m_Git.IsBranchTagNameUnique(L"master"));
	EXPECT_FALSE(m_Git.IsBranchTagNameUnique(L"normal-tag"));
	EXPECT_TRUE(m_Git.IsBranchTagNameUnique(L"also-signed"));
}

TEST_P(CBasicGitWithTestRepoFixture, BranchTagExists_IsBranchTagNameUnique)
{
	BranchTagExists_IsBranchTagNameUnique(m_Git);
}

TEST_P(CBasicGitWithTestRepoBareFixture, BranchTagExists_IsBranchTagNameUnique)
{
	BranchTagExists_IsBranchTagNameUnique(m_Git);
}

static void GetFullRefName(CGit& m_Git)
{
	EXPECT_STREQ(L"", m_Git.GetFullRefName(L"does_not_exist"));
	EXPECT_STREQ(L"refs/heads/master", m_Git.GetFullRefName(L"master"));
	EXPECT_STREQ(L"refs/remotes/origin/master", m_Git.GetFullRefName(L"origin/master"));
	EXPECT_STREQ(L"refs/tags/normal-tag", m_Git.GetFullRefName(L"normal-tag"));
	EXPECT_STREQ(L"refs/tags/also-signed", m_Git.GetFullRefName(L"also-signed"));

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe tag master HEAD~2");
	EXPECT_STREQ(L"", m_Git.GetFullRefName(L"master"));
	EXPECT_STREQ(L"refs/remotes/origin/master", m_Git.GetFullRefName(L"origin/master"));

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe branch normal-tag HEAD~2");
	EXPECT_STREQ(L"", m_Git.GetFullRefName(L"normal-tag"));

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe branch origin/master HEAD~2");
	EXPECT_STREQ(L"", m_Git.GetFullRefName(L"origin/master"));
}

TEST_P(CBasicGitWithTestRepoFixture, GetFullRefName)
{
	GetFullRefName(m_Git);

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --orphan orphanic");
	EXPECT_STREQ(L"", m_Git.GetFullRefName(L"orphanic"));
}

TEST_P(CBasicGitWithTestRepoBareFixture, GetFullRefName)
{
	GetFullRefName(m_Git);
}

TEST_P(CBasicGitWithEmptyRepositoryFixture, GetRemoteTrackedBranch)
{
	CString remote, branch;
	m_Git.GetRemoteTrackedBranchForHEAD(remote, branch);
	EXPECT_STREQ(L"", remote);
	EXPECT_STREQ(L"", branch);

	m_Git.GetRemoteTrackedBranch(L"master", remote, branch);
	EXPECT_STREQ(L"", remote);
	EXPECT_STREQ(L"", branch);

	m_Git.GetRemoteTrackedBranch(L"non-existing", remote, branch);
	EXPECT_STREQ(L"", remote);
	EXPECT_STREQ(L"", branch);
}

static void GetRemoteTrackedBranch(CGit& m_Git)
{
	CString remote, branch;
	m_Git.GetRemoteTrackedBranchForHEAD(remote, branch);
	EXPECT_STREQ(L"origin", remote);
	EXPECT_STREQ(L"master", branch);

	remote.Empty();
	branch.Empty();
	m_Git.GetRemoteTrackedBranch(L"master", remote, branch);
	EXPECT_STREQ(L"origin", remote);
	EXPECT_STREQ(L"master", branch);

	remote.Empty();
	branch.Empty();
	m_Git.GetRemoteTrackedBranch(L"non-existing", remote, branch);
	EXPECT_STREQ(L"", remote);
	EXPECT_STREQ(L"", branch);
}

TEST_P(CBasicGitWithTestRepoFixture, GetRemoteTrackedBranch)
{
	GetRemoteTrackedBranch(m_Git);
}

TEST_P(CBasicGitWithTestRepoBareFixture, GetRemoteTrackedBranch)
{
	GetRemoteTrackedBranch(m_Git);
}

TEST_P(CBasicGitWithEmptyRepositoryFixture, GetRemotePushBranch)
{
	CString remote, branch;
	m_Git.GetRemotePushBranch(L"master", remote, branch);
	EXPECT_STREQ(L"", remote);
	EXPECT_STREQ(L"", branch);

	m_Git.GetRemotePushBranch(L"non-existing", remote, branch);
	EXPECT_STREQ(L"", remote);
	EXPECT_STREQ(L"", branch);
}

static void GetRemotePushBranch(CGit& m_Git)
{
	CString remote, branch;
	m_Git.GetRemotePushBranch(L"master", remote, branch);
	EXPECT_STREQ(L"origin", remote);
	EXPECT_STREQ(L"master", branch);

	remote.Empty();
	branch.Empty();
	m_Git.GetRemotePushBranch(L"non-existing", remote, branch);
	EXPECT_STREQ(L"", remote);
	EXPECT_STREQ(L"", branch);

	CAutoRepository repo(m_Git.GetGitRepository());
	ASSERT_TRUE(repo.IsValid());
	CAutoConfig config(repo);
	ASSERT_TRUE(config.IsValid());

	remote.Empty();
	branch.Empty();
	EXPECT_EQ(0, git_config_set_string(config, "remote.pushDefault", "originpush2"));
	m_Git.GetRemotePushBranch(L"master", remote, branch);
	EXPECT_STREQ(L"originpush2", remote);
	EXPECT_STREQ(L"master", branch);

	remote.Empty();
	branch.Empty();
	EXPECT_EQ(0, git_config_set_string(config, "branch.master.pushremote", "originpush3"));
	m_Git.GetRemotePushBranch(L"master", remote, branch);
	EXPECT_STREQ(L"originpush3", remote);
	EXPECT_STREQ(L"master", branch);

	remote.Empty();
	branch.Empty();
	EXPECT_EQ(0, git_config_set_string(config, "branch.master.pushbranch", "masterbranch2"));
	m_Git.GetRemotePushBranch(L"master", remote, branch);
	EXPECT_STREQ(L"originpush3", remote);
	EXPECT_STREQ(L"masterbranch2", branch);

	remote.Empty();
	branch.Empty();
	m_Git.GetRemotePushBranch(L"non-existing", remote, branch);
	EXPECT_STREQ(L"originpush2", remote);
	EXPECT_STREQ(L"", branch);
}

TEST_P(CBasicGitWithTestRepoFixture, GetRemotePushBranch)
{
	GetRemotePushBranch(m_Git);
}

TEST_P(CBasicGitWithTestRepoBareFixture, GetRemotePushBranch)
{
	GetRemotePushBranch(m_Git);
}

static void IsUnbornBranchBasic(CGit& m_Git)
{
	EXPECT_FALSE(m_Git.IsUnbornBranch(L""));
	EXPECT_FALSE(m_Git.IsUnbornBranch(L"HEAD"));
	EXPECT_FALSE(m_Git.IsUnbornBranch(L"master"));
	EXPECT_FALSE(m_Git.IsUnbornBranch(L"refs/heads/master"));

	EXPECT_FALSE(m_Git.IsUnbornBranch(L"non-existing"));
}

static void IsUnbornBranch(CGit& m_Git)
{
	ASSERT_NO_FATAL_FAILURE(IsUnbornBranchBasic(m_Git));

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q a9d53b535cb49640a6099860ac4999f5a0857b91");
	ASSERT_NO_FATAL_FAILURE(IsUnbornBranchBasic(m_Git));

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --orphan orphanic");
	EXPECT_TRUE(m_Git.IsUnbornBranch(L""));
	EXPECT_TRUE(m_Git.IsUnbornBranch(L"HEAD"));
	EXPECT_TRUE(m_Git.IsUnbornBranch(L"orphanic"));
	EXPECT_TRUE(m_Git.IsUnbornBranch(L"refs/heads/orphanic"));
	EXPECT_FALSE(m_Git.IsUnbornBranch(L"master"));
}

TEST_P(CBasicGitWithTestRepoFixture, IsUnbornBranch)
{
	IsUnbornBranch(m_Git);
}

TEST_P(CBasicGitWithTestRepoBareFixture, IsUnbornBranch)
{
	IsUnbornBranchBasic(m_Git);
}

TEST_P(CBasicGitWithTestReftableRepoFixture, IsUnbornBranch)
{
	IsUnbornBranch(m_Git);
}

static void FETCHHEAD(CGit& m_Git, bool isBare, bool hasTreeRef, GIT_HASH_TYPE hashType)
{
	CString repoDir = m_Git.m_CurrentDir;
	if (!isBare)
		repoDir += L"\\.git";

	STRING_VECTOR list;
	EXPECT_EQ(0, m_Git.GetBranchList(list, nullptr));
	EXPECT_EQ(hasTreeRef ? 7U : 6U, list.size());
	list.clear();
	EXPECT_EQ(0, m_Git.GetBranchList(list, nullptr, CGit::BRANCH_LOCAL_F));
	EXPECT_EQ(hasTreeRef ? 7U : 6U, list.size());

	EXPECT_STREQ(L"HEAD", m_Git.FixBranchName(L"HEAD"));
	EXPECT_STREQ(L"master", m_Git.FixBranchName(L"master"));
	EXPECT_STREQ(L"non-existing", m_Git.FixBranchName(L"non-existing"));
	CString branch = L"master";
	EXPECT_STREQ(L"master", m_Git.FixBranchName_Mod(branch));
	EXPECT_STREQ(L"master", branch);
	branch = L"non-existing";
	EXPECT_STREQ(L"non-existing", m_Git.FixBranchName_Mod(branch));
	EXPECT_STREQ(L"non-existing", branch);
	CGitHash hash;
	EXPECT_NE(0, m_Git.GetHash(hash, L"FETCH_HEAD"));

	const auto masterHash = TestHash(L"b9ef30183497cdad5c30b88d32dc1bed7951dfeb", hashType);
	const CString masterLine = CString(masterHash) + L"\t\tbranch 'master' of https://code.google.com/p/tortoisegit\n";
	const CString extendHooksLine = TestSyntheticGitHash(L"737878a4e2eabfa4fab580867c2b060c70999d31", hashType).ToString() + L"\tnot-for-merge\tbranch 'extend_hooks' of https://code.google.com/p/tortoisegit\n";

	CString testFile = repoDir + L"\\FETCH_HEAD";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, masterLine + extendHooksLine));

	list.clear();
	EXPECT_EQ(0, m_Git.GetBranchList(list, nullptr));
	EXPECT_EQ(hasTreeRef ? 7U : 6U, list.size());
	list.clear();
	EXPECT_EQ(0, m_Git.GetBranchList(list, nullptr, CGit::BRANCH_LOCAL_F));
	EXPECT_EQ(hasTreeRef ? 8U : 7U, list.size());

	EXPECT_STREQ(L"master", m_Git.FixBranchName(L"master"));
	EXPECT_STREQ(L"non-existing", m_Git.FixBranchName(L"non-existing"));
	EXPECT_STREQ(masterHash, m_Git.FixBranchName(L"FETCH_HEAD"));
	branch = L"HEAD";
	EXPECT_STREQ(L"HEAD", m_Git.FixBranchName_Mod(branch));
	EXPECT_STREQ(L"HEAD", branch);
	branch = L"master";
	EXPECT_STREQ(L"master", m_Git.FixBranchName_Mod(branch));
	EXPECT_STREQ(L"master", branch);
	branch = L"non-existing";
	EXPECT_STREQ(L"non-existing", m_Git.FixBranchName_Mod(branch));
	EXPECT_STREQ(L"non-existing", branch);
	branch = L"FETCH_HEAD";
	EXPECT_STREQ(masterHash, m_Git.FixBranchName_Mod(branch));
	EXPECT_STREQ(masterHash, branch);
	EXPECT_EQ(0, m_Git.GetHash(hash, L"FETCH_HEAD"));
	EXPECT_STREQ(masterHash, hash.ToString());

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, extendHooksLine + masterLine));

	list.clear();
	EXPECT_EQ(0, m_Git.GetBranchList(list, nullptr));
	EXPECT_EQ(hasTreeRef ? 7U : 6U, list.size());
	list.clear();
	EXPECT_EQ(0, m_Git.GetBranchList(list, nullptr, CGit::BRANCH_LOCAL_F));
	EXPECT_EQ(hasTreeRef ? 8U : 7U, list.size());

	EXPECT_STREQ(masterHash, m_Git.FixBranchName(L"FETCH_HEAD"));
	branch = L"FETCH_HEAD";
	EXPECT_STREQ(masterHash, m_Git.FixBranchName_Mod(branch));
	EXPECT_STREQ(masterHash, branch);
	// libgit2 fails here
	//EXPECT_EQ(0, m_Git.GetHash(hash, L"FETCH_HEAD"));
	//EXPECT_STREQ(masterHash, hash.ToString());
}

TEST_P(CBasicGitWithTestRepoFixture, FETCHHEAD)
{
	FETCHHEAD(m_Git, false, true, GIT_HASH_TYPE::GIT_HASH_SHA1);
}

TEST_P(CBasicGitWithTestRepoBareFixture, FETCHHEAD)
{
	FETCHHEAD(m_Git, true, true, GIT_HASH_TYPE::GIT_HASH_SHA1);
}

TEST_P(CBasicGitWithTestReftableRepoFixture, FETCHHEAD)
{
	FETCHHEAD(m_Git, false, false, GIT_HASH_TYPE::GIT_HASH_SHA1);
}

TEST_P(CBasicGitWithTestSHA256RepoFixture, FETCHHEAD)
{
	FETCHHEAD(m_Git, false, false, GIT_HASH_TYPE::GIT_HASH_SHA256);
}

static void IsFastForward(CGit& m_Git, GIT_HASH_TYPE hashType)
{
	CGitHash commonAncestor;
	EXPECT_TRUE(m_Git.IsFastForward(L"origin/master", L"master", &commonAncestor));
	EXPECT_STREQ(TestHash(L"a9d53b535cb49640a6099860ac4999f5a0857b91", hashType), commonAncestor.ToString());

	EXPECT_FALSE(m_Git.IsFastForward(L"simple-conflict", L"master", &commonAncestor));
	EXPECT_STREQ(TestHash(L"b02add66f48814a73aa2f0876d6bbc8662d6a9a8", hashType), commonAncestor.ToString());
}

TEST_P(CBasicGitWithTestRepoFixture, IsFastForward)
{
	IsFastForward(m_Git, GIT_HASH_TYPE::GIT_HASH_SHA1);
}

TEST_P(CBasicGitWithTestSHA256RepoFixture, IsFastForward)
{
	IsFastForward(m_Git, GIT_HASH_TYPE::GIT_HASH_SHA256);
}

static void GetHash(CGit& m_Git, bool orphanedBranch, GIT_HASH_TYPE hashType)
{
	CGitHash hash;
	if (!orphanedBranch)
	{
		EXPECT_EQ(0, m_Git.GetHash(hash, L"HEAD"));
		EXPECT_STREQ(TestHash(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", hashType), hash.ToString());
		EXPECT_EQ(0, m_Git.GetHash(hash, L"HEAD~1"));
		EXPECT_STREQ(TestHash(L"1fc3c9688e27596d8717b54f2939dc951568f6cb", hashType), hash.ToString());
	}
	else
	{
		EXPECT_EQ(0, m_Git.GetHash(hash, L"HEAD"));
		EXPECT_TRUE(hash.IsEmpty());
		EXPECT_NE(0, m_Git.GetHash(hash, L"HEAD~1"));
	}
	EXPECT_EQ(0, m_Git.GetHash(hash, TestHash(L"ff1fbef1a54a9849afd4a5e94d2ca4d80d5b96c2", hashType)));
	EXPECT_STREQ(TestHash(L"ff1fbef1a54a9849afd4a5e94d2ca4d80d5b96c2", hashType), hash.ToString());
	EXPECT_EQ(0, m_Git.GetHash(hash, L"master"));
	EXPECT_STREQ(TestHash(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", hashType), hash.ToString());
	EXPECT_EQ(0, m_Git.GetHash(hash, L"origin/master"));
	EXPECT_STREQ(TestHash(L"a9d53b535cb49640a6099860ac4999f5a0857b91", hashType), hash.ToString());
	EXPECT_EQ(0, m_Git.GetHash(hash, TestHash(L"49ecdfff36bfe2b9b499b33e5034f427e2fa54dd", hashType)));
	EXPECT_STREQ(TestHash(L"49ecdfff36bfe2b9b499b33e5034f427e2fa54dd", hashType), hash.ToString());
	EXPECT_EQ(0, m_Git.GetHash(hash, L"normal-tag"));
	EXPECT_STREQ(TestHash(L"b9ef30183497cdad5c30b88d32dc1bed7951dfeb", hashType), hash.ToString());
	EXPECT_EQ(0, m_Git.GetHash(hash, L"all-files-signed"));
	EXPECT_STREQ(TestHash(L"ab555b2776c6b700ad93848d0dd050e7d08be779", hashType), hash.ToString()); // maybe we need automatically to dereference it
	EXPECT_EQ(0, m_Git.GetHash(hash, L"all-files-signed^{}"));
	EXPECT_STREQ(TestHash(L"313a41bc88a527289c87d7531802ab484715974f", hashType), hash.ToString());

	auto const nonExistingHash = TestSyntheticGitHash(L"fab555b2776c6b700fffffffffcccccaaaafe779", hashType).ToString();
	EXPECT_EQ(0, m_Git.GetHash(hash, nonExistingHash)); // a hash that does not exist, we don't check for its existence
	EXPECT_STREQ(nonExistingHash, hash.ToString());

	EXPECT_NE(0, m_Git.GetHash(hash, L""));
	EXPECT_NE(0, m_Git.GetHash(hash, L"non-existing"));
	EXPECT_NE(0, m_Git.GetHash(hash, L"orphanic"));
}

TEST_P(CBasicGitWithTestRepoFixture, GetHash)
{
	GetHash(m_Git, false, GIT_HASH_TYPE::GIT_HASH_SHA1);
}

TEST_P(CBasicGitWithTestRepoBareFixture, GetHash)
{
	GetHash(m_Git, false, GIT_HASH_TYPE::GIT_HASH_SHA1);
}

TEST_P(CBasicGitWithTestSHA256RepoFixture, GetHash)
{
	GetHash(m_Git, false, GIT_HASH_TYPE::GIT_HASH_SHA256);
}

TEST_P(CBasicGitWithTestRepoFixture, GetHash_OrphanBranch)
{
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --orphan orphanic");

	GetHash(m_Git, true, GIT_HASH_TYPE::GIT_HASH_SHA1);
}

TEST_P(CBasicGitWithEmptyRepositoryFixture, GetHash_EmptyRepo)
{
	CGitHash hash;
	EXPECT_EQ(0, m_Git.GetHash(hash, L"HEAD"));
	EXPECT_TRUE(hash.IsEmpty());
}

TEST_P(CBasicGitWithEmptyRepositoryFixture, GetEmptyBranchesTagsRefs)
{
	STRING_VECTOR branches;
	int current = -2;
	EXPECT_EQ(0, m_Git.GetBranchList(branches, &current));
	EXPECT_TRUE(branches.empty());
	EXPECT_EQ(-2, current); // not touched

	EXPECT_EQ(0, m_Git.GetBranchList(branches, &current, CGit::BRANCH_ALL));
	EXPECT_TRUE(branches.empty());
	EXPECT_EQ(-2, current); // not touched

	STRING_VECTOR tags;
	EXPECT_EQ(0, m_Git.GetTagList(tags));
	EXPECT_TRUE(tags.empty());

	STRING_VECTOR refs;
	EXPECT_EQ(0, m_Git.GetRefList(refs));
	EXPECT_TRUE(refs.empty());

	MAP_HASH_NAME map;
	EXPECT_EQ(0, m_Git.GetMapHashToFriendName(map));
	EXPECT_TRUE(map.empty());

	STRING_VECTOR remotes;
	EXPECT_EQ(0, m_Git.GetRemoteList(remotes));
	EXPECT_TRUE(remotes.empty());
}

static void GetBranchesTagsRefs(CGit& m_Git, config testConfig, bool hasTreeRef, GIT_HASH_TYPE hashType)
{
	size_t treeRefOffset = hasTreeRef ? 0 : 1;

	STRING_VECTOR branches;
	int current = -2;
	EXPECT_EQ(0, m_Git.GetBranchList(branches, &current));
	ASSERT_EQ(6U + treeRefOffset, branches.size());
	EXPECT_EQ(1, current);
	EXPECT_STREQ(L"forconflict", branches[0]);
	EXPECT_STREQ(L"master", branches[1]);
	EXPECT_STREQ(L"master2", branches[2]);
	EXPECT_STREQ(L"signed-commit", branches[3]);
	EXPECT_STREQ(L"simple-conflict", branches[4]);
	EXPECT_STREQ(L"subdir/branch", branches[5]);
	if (!hasTreeRef)
		EXPECT_STREQ(L"tree-ref", branches[6]);

	branches.clear();
	current = -2;
	EXPECT_EQ(0, m_Git.GetBranchList(branches, &current, CGit::BRANCH_ALL));
	ASSERT_EQ(8U + treeRefOffset, branches.size());
	EXPECT_EQ(1, current);
	EXPECT_STREQ(L"forconflict", branches[0]);
	EXPECT_STREQ(L"master", branches[1]);
	EXPECT_STREQ(L"master2", branches[2]);
	EXPECT_STREQ(L"signed-commit", branches[3]);
	EXPECT_STREQ(L"simple-conflict", branches[4]);
	EXPECT_STREQ(L"subdir/branch", branches[5]);
	if (!hasTreeRef)
		EXPECT_STREQ(L"tree-ref", branches[6]);
	EXPECT_STREQ(L"remotes/origin/HEAD", branches[6 + treeRefOffset]);
	EXPECT_STREQ(L"remotes/origin/master", branches[7 + treeRefOffset]);

	branches.clear();
	current = -2;
	EXPECT_EQ(0, m_Git.GetBranchList(branches, &current, CGit::BRANCH_ALL, true));
	ASSERT_EQ(7U + treeRefOffset, branches.size());
	EXPECT_EQ(-2, current); // not touched
	EXPECT_STREQ(L"forconflict", branches[0]);
	EXPECT_STREQ(L"master2", branches[1]);
	EXPECT_STREQ(L"signed-commit", branches[2]);
	EXPECT_STREQ(L"simple-conflict", branches[3]);
	EXPECT_STREQ(L"subdir/branch", branches[4]);
	if (!hasTreeRef)
		EXPECT_STREQ(L"tree-ref", branches[5]);
	EXPECT_STREQ(L"remotes/origin/HEAD", branches[5 + treeRefOffset]);
	EXPECT_STREQ(L"remotes/origin/master", branches[6 + treeRefOffset]);

	branches.clear();
	EXPECT_EQ(0, m_Git.GetBranchList(branches, nullptr, CGit::BRANCH_ALL, true));
	ASSERT_EQ(7U + treeRefOffset, branches.size());
	EXPECT_STREQ(L"forconflict", branches[0]);
	EXPECT_STREQ(L"master2", branches[1]);
	EXPECT_STREQ(L"signed-commit", branches[2]);
	EXPECT_STREQ(L"simple-conflict", branches[3]);
	EXPECT_STREQ(L"subdir/branch", branches[4]);
	if (!hasTreeRef)
		EXPECT_STREQ(L"tree-ref", branches[5]);
	EXPECT_STREQ(L"remotes/origin/HEAD", branches[5 + treeRefOffset]);
	EXPECT_STREQ(L"remotes/origin/master", branches[6 + treeRefOffset]);

	branches.clear();
	current = -2;
	EXPECT_EQ(0, m_Git.GetBranchList(branches, &current, CGit::BRANCH_REMOTE));
	ASSERT_EQ(2U, branches.size());
	EXPECT_EQ(-2, current); // not touched
	EXPECT_STREQ(L"remotes/origin/HEAD", branches[0]);
	EXPECT_STREQ(L"remotes/origin/master", branches[1]);

	STRING_VECTOR tags;
	EXPECT_EQ(0, m_Git.GetTagList(tags));
	ASSERT_EQ(3U, tags.size());
	EXPECT_STREQ(L"all-files-signed", tags[0]);
	EXPECT_STREQ(L"also-signed", tags[1]);
	EXPECT_STREQ(L"normal-tag", tags[2]);

	STRING_VECTOR refs;
	EXPECT_EQ(0, m_Git.GetRefList(refs));
	ASSERT_EQ(13U + treeRefOffset, refs.size());
	EXPECT_STREQ(L"refs/heads/forconflict", refs[0]);
	EXPECT_STREQ(L"refs/heads/master", refs[1]);
	EXPECT_STREQ(L"refs/heads/master2", refs[2]);
	EXPECT_STREQ(L"refs/heads/signed-commit", refs[3]);
	EXPECT_STREQ(L"refs/heads/simple-conflict", refs[4]);
	EXPECT_STREQ(L"refs/heads/subdir/branch", refs[5]);
	if (!hasTreeRef)
		EXPECT_STREQ(L"refs/heads/tree-ref", refs[6]);
	EXPECT_STREQ(L"refs/notes/commits", refs[6 + treeRefOffset]);
	EXPECT_STREQ(L"refs/remotes/origin/HEAD", refs[7 + treeRefOffset]);
	EXPECT_STREQ(L"refs/remotes/origin/master", refs[8 + treeRefOffset]);
	EXPECT_STREQ(L"refs/stash", refs[9 + treeRefOffset]);
	EXPECT_STREQ(L"refs/tags/all-files-signed", refs[10 + treeRefOffset]);
	EXPECT_STREQ(L"refs/tags/also-signed", refs[11 + treeRefOffset]);
	EXPECT_STREQ(L"refs/tags/normal-tag", refs[12 + treeRefOffset]);

	MAP_HASH_NAME map;
	EXPECT_EQ(0, m_Git.GetMapHashToFriendName(map));
	if (testConfig == GIT_CLI || testConfig == LIBGIT)
		ASSERT_EQ(13U + treeRefOffset, map.size()); // also contains the undereferenced tags with hashes
	else
		ASSERT_EQ(11U + treeRefOffset, map.size());

	ASSERT_EQ(1U, map[TestGitHash(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", hashType)].size());
	EXPECT_STREQ(L"refs/heads/master", map[TestGitHash(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", hashType)][0]);
	ASSERT_EQ(1U, map[TestGitHash(L"4c5c93d2a0b368bc4570d5ec02ab03b9c4334d44", hashType)].size());
	EXPECT_STREQ(L"refs/heads/signed-commit", map[TestGitHash(L"4c5c93d2a0b368bc4570d5ec02ab03b9c4334d44", hashType)][0]);
	ASSERT_EQ(1U, map[TestGitHash(L"31ff87c86e9f6d3853e438cb151043f30f09029a", hashType)].size());
	EXPECT_STREQ(L"refs/heads/subdir/branch", map[TestGitHash(L"31ff87c86e9f6d3853e438cb151043f30f09029a", hashType)][0]);
	ASSERT_EQ(1U, map[TestGitHash(L"5e702e1712aa6f8cd8e0328a87be006f3a923710", hashType)].size());
	EXPECT_STREQ(L"refs/notes/commits", map[TestGitHash(L"5e702e1712aa6f8cd8e0328a87be006f3a923710", hashType)][0]);
	ASSERT_EQ(1U, map[TestGitHash(L"18da7c332dcad0f37f9977d9176dce0b0c66f3eb", hashType)].size());
	EXPECT_STREQ(L"refs/stash", map[TestGitHash(L"18da7c332dcad0f37f9977d9176dce0b0c66f3eb", hashType)][0]);
	ASSERT_EQ(1U, map[TestGitHash(L"c5b89de0335fd674e2e421ac4543098cb2f22cde", hashType)].size());
	EXPECT_STREQ(L"refs/heads/simple-conflict", map[TestGitHash(L"c5b89de0335fd674e2e421ac4543098cb2f22cde", hashType)][0]);
	ASSERT_EQ(1U, map[TestGitHash(L"10385764a4d42d7428bbeb245015f8f338fc1e40", hashType)].size());
	EXPECT_STREQ(L"refs/heads/forconflict", map[TestGitHash(L"10385764a4d42d7428bbeb245015f8f338fc1e40", hashType)][0]);
	ASSERT_EQ(2U, map[TestGitHash(L"49ecdfff36bfe2b9b499b33e5034f427e2fa54dd", hashType)].size());
	EXPECT_STREQ(L"refs/heads/master2", map[TestGitHash(L"49ecdfff36bfe2b9b499b33e5034f427e2fa54dd", hashType)][0]);
	EXPECT_STREQ(L"refs/tags/also-signed^{}", map[TestGitHash(L"49ecdfff36bfe2b9b499b33e5034f427e2fa54dd", hashType)][1]);
	ASSERT_EQ(1U, map[TestGitHash(L"b9ef30183497cdad5c30b88d32dc1bed7951dfeb", hashType)].size());
	EXPECT_STREQ(L"refs/tags/normal-tag", map[TestGitHash(L"b9ef30183497cdad5c30b88d32dc1bed7951dfeb", hashType)][0]);
	ASSERT_EQ(2U, map[TestGitHash(L"a9d53b535cb49640a6099860ac4999f5a0857b91", hashType)].size());
	EXPECT_STREQ(L"refs/remotes/origin/HEAD", map[TestGitHash(L"a9d53b535cb49640a6099860ac4999f5a0857b91", hashType)][0]);
	EXPECT_STREQ(L"refs/remotes/origin/master", map[TestGitHash(L"a9d53b535cb49640a6099860ac4999f5a0857b91", hashType)][1]);
	ASSERT_EQ(1U, map[TestGitHash(L"313a41bc88a527289c87d7531802ab484715974f", hashType)].size());
	EXPECT_STREQ(L"refs/tags/all-files-signed^{}", map[TestGitHash(L"313a41bc88a527289c87d7531802ab484715974f", hashType)][0]);

	STRING_VECTOR remotes;
	EXPECT_EQ(0, m_Git.GetRemoteList(remotes));
	ASSERT_EQ(1U, remotes.size());
	EXPECT_STREQ(L"origin", remotes[0]);

	EXPECT_EQ(-1, m_Git.DeleteRef(L"refs/tags/gibbednet"));
	branches.clear();
	EXPECT_EQ(0, m_Git.GetBranchList(branches, nullptr, CGit::BRANCH_ALL));
	EXPECT_EQ(8U + treeRefOffset, branches.size());
	tags.clear();
	EXPECT_EQ(0, m_Git.GetTagList(tags));
	EXPECT_EQ(3U, tags.size());
	refs.clear();
	EXPECT_EQ(0, m_Git.GetRefList(refs));
	EXPECT_EQ(13U + treeRefOffset, refs.size());

	EXPECT_EQ(-1, m_Git.DeleteRef(L"refs/heads/gibbednet"));
	branches.clear();
	EXPECT_EQ(0, m_Git.GetBranchList(branches, nullptr, CGit::BRANCH_ALL));
	EXPECT_EQ(8U + treeRefOffset, branches.size());
	tags.clear();
	EXPECT_EQ(0, m_Git.GetTagList(tags));
	EXPECT_EQ(3U, tags.size());
	refs.clear();
	EXPECT_EQ(0, m_Git.GetRefList(refs));
	EXPECT_EQ(13U + treeRefOffset, refs.size());

	EXPECT_EQ(-1, m_Git.DeleteRef(L"refs/remotes/origin/gibbednet"));
	branches.clear();
	EXPECT_EQ(0, m_Git.GetBranchList(branches, nullptr, CGit::BRANCH_ALL));
	EXPECT_EQ(8U + treeRefOffset, branches.size());
	tags.clear();
	EXPECT_EQ(0, m_Git.GetTagList(tags));
	EXPECT_EQ(3U, tags.size());
	refs.clear();
	EXPECT_EQ(0, m_Git.GetRefList(refs));
	EXPECT_EQ(13U + treeRefOffset, refs.size());

	EXPECT_EQ(0, m_Git.DeleteRef(L"refs/tags/normal-tag"));
	branches.clear();
	EXPECT_EQ(0, m_Git.GetBranchList(branches, nullptr, CGit::BRANCH_ALL));
	EXPECT_EQ(8U + treeRefOffset, branches.size());
	tags.clear();
	EXPECT_EQ(0, m_Git.GetTagList(tags));
	EXPECT_EQ(2U, tags.size());
	refs.clear();
	EXPECT_EQ(0, m_Git.GetRefList(refs));
	EXPECT_EQ(12U + treeRefOffset, refs.size());

	EXPECT_EQ(0, m_Git.DeleteRef(L"refs/tags/all-files-signed^{}"));
	branches.clear();
	EXPECT_EQ(0, m_Git.GetBranchList(branches, nullptr, CGit::BRANCH_ALL));
	EXPECT_EQ(8U + treeRefOffset, branches.size());
	tags.clear();
	EXPECT_EQ(0, m_Git.GetTagList(tags));
	EXPECT_EQ(1U, tags.size());
	refs.clear();
	EXPECT_EQ(0, m_Git.GetRefList(refs));
	EXPECT_EQ(11U + treeRefOffset, refs.size());

	EXPECT_EQ(0, m_Git.DeleteRef(L"refs/heads/subdir/branch"));
	branches.clear();
	EXPECT_EQ(0, m_Git.GetBranchList(branches, nullptr, CGit::BRANCH_ALL));
	EXPECT_EQ(7U + treeRefOffset, branches.size());
	tags.clear();
	EXPECT_EQ(0, m_Git.GetTagList(tags));
	EXPECT_EQ(1U, tags.size());
	refs.clear();
	EXPECT_EQ(0, m_Git.GetRefList(refs));
	EXPECT_EQ(10U + treeRefOffset, refs.size());

	EXPECT_EQ(0, m_Git.DeleteRef(L"refs/remotes/origin/master")); // refs/remotes/origin/HEAD is still there, but dangling, so ignore it as does "git.exe show-ref -d", cf. issue #2926
	branches.clear();
	EXPECT_EQ(0, m_Git.GetBranchList(branches, nullptr, CGit::BRANCH_ALL));
	EXPECT_EQ(5U + treeRefOffset, branches.size());
	tags.clear();
	EXPECT_EQ(0, m_Git.GetTagList(tags));
	EXPECT_EQ(1U, tags.size());
	refs.clear();
	EXPECT_EQ(0, m_Git.GetRefList(refs));
	EXPECT_EQ(8U + treeRefOffset, refs.size());
	MAP_HASH_NAME map2;
	EXPECT_EQ(0, m_Git.GetMapHashToFriendName(map2));
	EXPECT_TRUE(map2.find(TestGitHash(L"a9d53b535cb49640a6099860ac4999f5a0857b91", hashType)) == map2.end());
	if (testConfig == GIT_CLI || testConfig == LIBGIT)
		EXPECT_EQ(8U + treeRefOffset, map2.size()); // also contains the undereferenced tags with hashes
	else
		EXPECT_EQ(7U + treeRefOffset, map2.size());
}

TEST_P(CBasicGitWithTestRepoFixture, GetBranchesTagsRefs)
{
	GetBranchesTagsRefs(m_Git, GetParam(), false, GIT_HASH_TYPE::GIT_HASH_SHA1);
}

TEST_P(CBasicGitWithTestRepoBareFixture, GetBranchesTagsRefs)
{
	GetBranchesTagsRefs(m_Git, GetParam(), false, GIT_HASH_TYPE::GIT_HASH_SHA1);
}

TEST_P(CBasicGitWithTestReftableRepoFixture, GetBranchesTagsRefs)
{
	GetBranchesTagsRefs(m_Git, GetParam(), true, GIT_HASH_TYPE::GIT_HASH_SHA1);
}

TEST_P(CBasicGitWithTestSHA256RepoFixture, GetBranchesTagsRefs)
{
	GetBranchesTagsRefs(m_Git, GetParam(), true, GIT_HASH_TYPE::GIT_HASH_SHA256);
}

TEST_P(CBasicGitWithTestRepoFixture, GetBranchList_orphan)
{
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --orphan orphanic");

	STRING_VECTOR branches;
	int current = -2;
	EXPECT_EQ(0, m_Git.GetBranchList(branches, &current));
	ASSERT_EQ(7U, branches.size());
	EXPECT_EQ(-2, current);
	EXPECT_STREQ(L"forconflict", branches[0]);
	EXPECT_STREQ(L"master", branches[1]);
	EXPECT_STREQ(L"master2", branches[2]);
	EXPECT_STREQ(L"signed-commit", branches[3]);
	EXPECT_STREQ(L"simple-conflict", branches[4]);
	EXPECT_STREQ(L"subdir/branch", branches[5]);
	EXPECT_STREQ(L"tree-ref", branches[6]);
}

TEST_P(CBasicGitWithTestRepoFixture, GetBranchList_utf8)
{
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q -b branch_\u570B\u7ACB1d\u043A");

	STRING_VECTOR branches;
	int current = -2;
	EXPECT_EQ(0, m_Git.GetBranchList(branches, &current));
	ASSERT_EQ(8U, branches.size());
	EXPECT_EQ(0, current);
	EXPECT_STREQ(L"branch_\u570B\u7ACB1d\u043A", branches[0]);
	EXPECT_STREQ(L"forconflict", branches[1]);
	EXPECT_STREQ(L"master", branches[2]);
	EXPECT_STREQ(L"master2", branches[3]);
	EXPECT_STREQ(L"signed-commit", branches[4]);
	EXPECT_STREQ(L"simple-conflict", branches[5]);
	EXPECT_STREQ(L"subdir/branch", branches[6]);
	EXPECT_STREQ(L"tree-ref", branches[7]);
}

TEST_P(CBasicGitWithTestRepoFixture, GetBranchList_detachedhead)
{
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q a9d53b535cb49640a6099860ac4999f5a0857b91");

	STRING_VECTOR branches;
	int current = -2;
	EXPECT_EQ(0, m_Git.GetBranchList(branches, &current));
	ASSERT_EQ(7U, branches.size());
	EXPECT_EQ(-2, current);
	EXPECT_STREQ(L"forconflict", branches[0]);
	EXPECT_STREQ(L"master", branches[1]);
	EXPECT_STREQ(L"master2", branches[2]);
	EXPECT_STREQ(L"signed-commit", branches[3]);
	EXPECT_STREQ(L"simple-conflict", branches[4]);
	EXPECT_STREQ(L"subdir/branch", branches[5]);
	EXPECT_STREQ(L"tree-ref", branches[6]);

	branches.clear();
	current = -2;
	EXPECT_EQ(0, m_Git.GetBranchList(branches, &current, CGit::BRANCH_LOCAL, true));
	ASSERT_EQ(7U, branches.size());
	EXPECT_EQ(-2, current);
	EXPECT_STREQ(L"forconflict", branches[0]);
	EXPECT_STREQ(L"master", branches[1]);
	EXPECT_STREQ(L"master2", branches[2]);
	EXPECT_STREQ(L"signed-commit", branches[3]);
	EXPECT_STREQ(L"simple-conflict", branches[4]);
	EXPECT_STREQ(L"subdir/branch", branches[5]);
	EXPECT_STREQ(L"tree-ref", branches[6]);

	EXPECT_GIT_RUN_OK_EMPTY(g_Git, L"git.exe checkout -q -b " + CGit::QuoteParameter(L"(HEAD") + L" a9d53b535cb49640a6099860ac4999f5a0857b91");

	branches.clear();
	current = -2;
	EXPECT_EQ(0, m_Git.GetBranchList(branches, &current));
	ASSERT_EQ(8U, branches.size());
	EXPECT_EQ(0, current);
	EXPECT_STREQ(L"(HEAD", branches[0]);
	EXPECT_STREQ(L"forconflict", branches[1]);
	EXPECT_STREQ(L"master", branches[2]);
	EXPECT_STREQ(L"master2", branches[3]);
	EXPECT_STREQ(L"signed-commit", branches[4]);
	EXPECT_STREQ(L"simple-conflict", branches[5]);
	EXPECT_STREQ(L"subdir/branch", branches[6]);
	EXPECT_STREQ(L"tree-ref", branches[7]);
}

TEST_P(CBasicGitWithEmptyBareRepositoryFixture, GetEmptyBranchesTagsRefs)
{
	EXPECT_EXPECTED_STREQ(L"master", m_Git.GetCurrentBranch());

	STRING_VECTOR branches;
	int current = -2;
	EXPECT_EQ(0, m_Git.GetBranchList(branches, &current));
	EXPECT_TRUE(branches.empty());
	EXPECT_EQ(-2, current); // not touched

	EXPECT_EQ(0, m_Git.GetBranchList(branches, &current, CGit::BRANCH_ALL));
	EXPECT_TRUE(branches.empty());
	EXPECT_EQ(-2, current); // not touched

	STRING_VECTOR tags;
	EXPECT_EQ(0, m_Git.GetTagList(tags));
	EXPECT_TRUE(tags.empty());

	STRING_VECTOR refs;
	EXPECT_EQ(0, m_Git.GetRefList(refs));
	EXPECT_TRUE(refs.empty());

	MAP_HASH_NAME map;
	EXPECT_EQ(0, m_Git.GetMapHashToFriendName(map));
	EXPECT_TRUE(map.empty());

	STRING_VECTOR remotes;
	EXPECT_EQ(0, m_Git.GetRemoteList(remotes));
	EXPECT_TRUE(remotes.empty());
}

TEST_P(CBasicGitWithEmptyRepositoryFixture, CheckCleanWorkTree)
{
	// this test is known to fail with cygwin and also not enabled by default
	if (GetParam() == LIBGIT2_ALL && CGit::ms_bCygwinGit)
		return;

	CString testFile = m_Dir.GetTempDir() + L"\\test.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"this is testing file."));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add test.txt");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe commit -m \"Add test.txt\"");
	// repo with 1 versioned file
	EXPECT_TRUE(m_Git.CheckCleanWorkTree());
	EXPECT_TRUE(m_Git.CheckCleanWorkTree(true));

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"Overwriting this testing file."));
	// repo with 1 modified versioned file
	EXPECT_FALSE(m_Git.CheckCleanWorkTree());
	EXPECT_FALSE(m_Git.CheckCleanWorkTree(true));

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add test.txt");
	// repo with 1 modified versioned and staged file
	EXPECT_FALSE(m_Git.CheckCleanWorkTree());
	EXPECT_TRUE(m_Git.CheckCleanWorkTree(true));

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe commit -m \"Modified test.txt\"");
	testFile = m_Dir.GetTempDir() + L"\\test2.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"this is ANOTHER testing file."));
	EXPECT_TRUE(m_Git.CheckCleanWorkTree());
	EXPECT_TRUE(m_Git.CheckCleanWorkTree(true));

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --orphan orphanic");
	EXPECT_FALSE(m_Git.CheckCleanWorkTree());
	EXPECT_FALSE(m_Git.CheckCleanWorkTree(true));
}

TEST_P(CBasicGitWithTestRepoFixture, GetTagInfo)
{
	CString output;
	EXPECT_EQ(0, m_Git.GetTagInfo(L"refs/tags/all-files-signed", output, [](const __time64_t time) { EXPECT_EQ(1425490937, time); return L"DATE"; }));
	EXPECT_STREQ(L"tag all-files-signed\ntagger Sven Strickroth <email@cs-ware.de> DATE\n\nSigned tag\n-----BEGIN PGP SIGNATURE-----\nVersion: GnuPG v1.4.13 (MingW32)\n\niEYEABECAAYFAlT3RAEACgkQFkZnpPWp1MQ8igCffp485VEKdcgWPR/2dhkkE7ub\nB50AoLmVj/oGcJYKnKag4WqHyi1zoaTU\n=0WTc\n-----END PGP SIGNATURE-----\n", output);

	output.Empty();
	EXPECT_EQ(-1, m_Git.GetTagInfo(L"refs/tags/normal-tag", output, [](const __time64_t time) { EXPECT_EQ(0, time); return L"DATE"; }));
}

TEST(CGit, CEnvironment)
{
	CEnvironment env;
	const LPWSTR* basePtr = env;
	ASSERT_TRUE(basePtr);
	EXPECT_FALSE(*basePtr);
	EXPECT_TRUE(env.empty());
	env.SetEnv(L"not-found", nullptr);
	EXPECT_FALSE(static_cast<wchar_t*>(env));
	EXPECT_STREQ(L"", env.GetEnv(L"test"));
	env.SetEnv(L"key1", L"value1");
	EXPECT_STREQ(L"value1", env.GetEnv(L"key1"));
	EXPECT_STREQ(L"value1", env.GetEnv(L"kEy1")); // check case insensitivity
	EXPECT_TRUE(*basePtr);
	EXPECT_EQ(static_cast<wchar_t*>(env), *basePtr);
	EXPECT_FALSE(env.empty());
	EXPECT_STREQ(L"value1", env.GetEnv(L"key1"));
	env.SetEnv(L"key1", nullptr); // delete first
	EXPECT_FALSE(*basePtr);
	EXPECT_EQ(static_cast<wchar_t*>(env), *basePtr);
	EXPECT_TRUE(env.empty());
	env.SetEnv(L"key1", L"value1");
	EXPECT_STREQ(L"value1", env.GetEnv(L"key1"));
	EXPECT_TRUE(*basePtr);
	EXPECT_EQ(static_cast<wchar_t*>(env), *basePtr);
	EXPECT_FALSE(env.empty());
	env.SetEnv(L"key2", L"value2");
	EXPECT_STREQ(L"value1", env.GetEnv(L"key1"));
	EXPECT_STREQ(L"value2", env.GetEnv(L"key2"));
	EXPECT_EQ(static_cast<wchar_t*>(env), *basePtr);
	env.SetEnv(L"not-found", nullptr);
	EXPECT_STREQ(L"value1", env.GetEnv(L"key1"));
	EXPECT_STREQ(L"value2", env.GetEnv(L"key2"));
	env.SetEnv(L"key2", nullptr); // delete last
	EXPECT_STREQ(L"value1", env.GetEnv(L"key1"));
	EXPECT_STREQ(L"", env.GetEnv(L"key2"));
	env.SetEnv(L"key3", L"value3");
	EXPECT_STREQ(L"value1", env.GetEnv(L"key1"));
	EXPECT_STREQ(L"value3", env.GetEnv(L"key3"));
	env.SetEnv(L"key4", L"value4");
	env.SetEnv(L"value3", nullptr); // delete middle
	EXPECT_STREQ(L"value1", env.GetEnv(L"key1"));
	EXPECT_STREQ(L"value4", env.GetEnv(L"key4"));
	env.SetEnv(L"key5", L"value5");
	EXPECT_STREQ(L"value1", env.GetEnv(L"key1"));
	EXPECT_STREQ(L"value4", env.GetEnv(L"key4"));
	EXPECT_STREQ(L"value5", env.GetEnv(L"key5"));
	env.SetEnv(L"key4", L"value4a");
	EXPECT_STREQ(L"value1", env.GetEnv(L"key1"));
	EXPECT_STREQ(L"value4a", env.GetEnv(L"key4"));
	EXPECT_STREQ(L"value5", env.GetEnv(L"key5"));
	env.SetEnv(L"key5", L"value5a");
	EXPECT_STREQ(L"value1", env.GetEnv(L"key1"));
	EXPECT_STREQ(L"value4a", env.GetEnv(L"key4"));
	EXPECT_STREQ(L"value5a", env.GetEnv(L"key5"));
#pragma warning(push)
#pragma warning(disable: 4996)
	CString windir = _wgetenv(L"windir");
#pragma warning(pop)
	env.CopyProcessEnvironment();
	EXPECT_STREQ(windir, env.GetEnv(L"windir"));
	EXPECT_STREQ(L"value1", env.GetEnv(L"key1"));
	EXPECT_STREQ(L"value4a", env.GetEnv(L"key4"));
	EXPECT_STREQ(L"value5a", env.GetEnv(L"key5"));
	env.clear();
	EXPECT_FALSE(*basePtr);
	EXPECT_TRUE(env.empty());
	EXPECT_STREQ(L"", env.GetEnv(L"key4"));
	env.CopyProcessEnvironment();
	EXPECT_STREQ(windir, env.GetEnv(L"windir"));
	EXPECT_TRUE(*basePtr);

	// make sure baseptr always points to current values
	EXPECT_EQ(static_cast<wchar_t*>(env), *basePtr);

	env.clear();
	CString path = L"c:\\windows;c:\\windows\\system32";
	env.SetEnv(L"PATH", path);
	env.AddToPath(L"");
	EXPECT_STREQ(path, env.GetEnv(L"PATH"));
	env.AddToPath(L"c:\\windows");
	EXPECT_STREQ(path, env.GetEnv(L"PATH"));
	env.AddToPath(L"c:\\windows\\");
	EXPECT_STREQ(path, env.GetEnv(L"PATH"));
	env.AddToPath(L"c:\\windows\\system32");
	EXPECT_STREQ(path, env.GetEnv(L"PATH"));
	env.AddToPath(L"c:\\windows\\system32\\");
	EXPECT_STREQ(path, env.GetEnv(L"PATH"));
	path += L";c:\\windows\\system";
	env.AddToPath(L"c:\\windows\\system");
	EXPECT_STREQ(path, env.GetEnv(L"PATH"));
	path += L";c:\\test";
	env.AddToPath(L"c:\\test\\");
	EXPECT_STREQ(path, env.GetEnv(L"PATH"));
	env.AddToPath(L"c:\\test\\");
	EXPECT_STREQ(path, env.GetEnv(L"PATH"));
	env.AddToPath(L"c:\\test");
	EXPECT_STREQ(path, env.GetEnv(L"PATH"));
	path = L"c:\\windows;c:\\windows\\system32;";
	env.SetEnv(L"PATH", path);
	env.AddToPath(L"");
	EXPECT_STREQ(path, env.GetEnv(L"PATH"));
	env.AddToPath(L"c:\\test");
	path += L"c:\\test";
	EXPECT_STREQ(path, env.GetEnv(L"PATH"));

	// also test copy constructor
	CEnvironment env2(env);
	EXPECT_EQ(static_cast<wchar_t*>(env2), *static_cast<const LPWSTR*>(env2));
	EXPECT_NE(static_cast<wchar_t*>(env2), *basePtr);

	// also test assignment operation
	CEnvironment env3a;
	basePtr = env3a;
	env3a.SetEnv(L"something", L"else");
	CEnvironment env3b;
	env3b = env3a;
	EXPECT_FALSE(env3b.empty());
	EXPECT_EQ(static_cast<const LPWSTR*>(env3a), basePtr);
	EXPECT_EQ(static_cast<wchar_t*>(env3a), *basePtr);
	EXPECT_NE(static_cast<wchar_t*>(env3b), *basePtr);
}

static void GetOneFile(CGit& m_Git)
{
	CString tmpFile = GetTempFile();
	ASSERT_STRNE(L"", tmpFile);
	EXPECT_EQ(0, m_Git.GetOneFile(L"b9ef30183497cdad5c30b88d32dc1bed7951dfeb", CTGitPath(L"utf8-nobom.txt"), tmpFile));
	CString fileContents;
	EXPECT_EQ(true, CStringUtils::ReadStringFromTextFile(tmpFile, fileContents));
	struct _stat32 stat_buf = { 0 };
	EXPECT_EQ(0, _wstat32(tmpFile, &stat_buf));
	EXPECT_EQ(139, stat_buf.st_size);
	EXPECT_EQ(108, fileContents.GetLength());
	EXPECT_STREQ(L"ä#äf34ööcöäß€9875oe\r\nfgdjkglsfdg\r\nöäöü45g\r\nfdgi&§$%&hfdsgä\r\nä#äf34öööäß€9875oe\r\nöäcüpfgmfdg\r\n€fgfdsg\r\n45\r\näü", fileContents);
	::DeleteFile(tmpFile);
}

static void GetOneFile_utf8(CGit& m_Git)
{
	CString tmpFile = GetTempFile();
	ASSERT_STRNE(L"", tmpFile);
	EXPECT_EQ(0, m_Git.GetOneFile(L"4c5c93d2a0b368bc4570d5ec02ab03b9c4334d44", CTGitPath(L"newfiles2 - Cöpy.txt"), tmpFile));
	CString fileContents;
	EXPECT_EQ(true, CStringUtils::ReadStringFromTextFile(tmpFile, fileContents));
	struct _stat32 stat_buf {};
	EXPECT_EQ(0, _wstat32(tmpFile, &stat_buf));
	EXPECT_EQ(14, stat_buf.st_size);
	EXPECT_EQ(14, fileContents.GetLength());
	EXPECT_STREQ(L"more new stuff", fileContents);
	::DeleteFile(tmpFile);
}

static void GetOneFile_NotFound(CGit& m_Git)
{
	CString tmpFile = GetTempFile();
	ASSERT_STRNE(L"", tmpFile);
	EXPECT_EQ(GIT_ENOTFOUND, m_Git.GetOneFile(L"b9ef30183497cdad5c30b88d32dc1bed7951dfeb", CTGitPath(L"missing.txt"), tmpFile));
}

static void GetOneFile_InvalidRef(CGit& m_Git)
{
	CString tmpFile = GetTempFile();
	ASSERT_STRNE(L"", tmpFile);
	EXPECT_EQ(-1, m_Git.GetOneFile(L"b9ef30183497cdaffffffffffffffbed7951dfeb", CTGitPath(L"utf8-nobom.txt"), tmpFile));
}

TEST_P(CBasicGitWithTestRepoFixture, GetOneFile)
{
	GetOneFile(m_Git);
	GetOneFile_utf8(m_Git);
	GetOneFile_NotFound(m_Git);
	GetOneFile_InvalidRef(m_Git);

	// clean&smudge filters are not available for GetOneFile without libigt2
	if (GetParam() == GIT_CLI || GetParam() == LIBGIT)
		return;

	CString cleanFilterFilename = m_Git.m_CurrentDir + L"\\clean_filter_openssl";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(cleanFilterFilename, L"#!/bin/bash\nopenssl version | grep -q \" 1\\\\.0\\\\.\"\nif [[ $? = 0 ]]; then\n\topenssl enc -base64 -aes-256-ecb -S FEEDDEADBEEF -k PASS_FIXED\n\techo 1.0>openssl10\nelse\n\topenssl enc -base64 -pbkdf2 -aes-256-ecb -nosalt -k PASS_FIXED\nfi\n"));
	CString smudgeFilterFilename = m_Git.m_CurrentDir + L"\\smudge_filter_openssl";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(smudgeFilterFilename, L"#!/bin/bash\nopenssl version | grep -q \" 1\\\\.0\\\\.\"\nif [[ $? = 0 ]]; then\n\topenssl enc -d -base64 -aes-256-ecb -k PASS_FIXED\nelse\n\topenssl enc -d -base64 -pbkdf2 -aes-256-ecb -nosalt -k PASS_FIXED\nfi\n"));

	CAutoRepository repo(m_Git.GetGitRepository());
	ASSERT_TRUE(repo.IsValid());
	CAutoConfig config(repo);
	ASSERT_TRUE(config.IsValid());
	CStringA path = CUnicodeUtils::GetUTF8(m_Git.m_CurrentDir);
	path.Replace('\\', '/');
	EXPECT_EQ(0, git_config_set_string(config, "filter.openssl.clean", path + "/clean_filter_openssl"));
	EXPECT_EQ(0, git_config_set_string(config, "filter.openssl.smudge", path + "/smudge_filter_openssl"));
	EXPECT_EQ(0, git_config_set_bool(config, "filter.openssl.required", 1));

	CString attributesFile = m_Git.m_CurrentDir + L"\\.gitattributes";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(attributesFile, L"*.enc filter=openssl\n"));

	CString encryptedFileOne = m_Git.m_CurrentDir + L"\\1.enc";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(encryptedFileOne, L"This should be encrypted...\nAnd decrypted on the fly\n"));

	CString encryptedFileTwo = m_Git.m_CurrentDir + L"\\2.enc";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(encryptedFileTwo, L"This should also be encrypted...\nAnd also decrypted on the fly\n"));

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add 1.enc");

	CAutoIndex index;
	ASSERT_EQ(0, git_repository_index(index.GetPointer(), repo));
	EXPECT_EQ(0, git_index_add_bypath(index, "2.enc"));
	EXPECT_EQ(0, git_index_write(index));

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe commit -m \"Message\"");

	CString fileContents;
	CString tmpFile = GetTempFile();
	ASSERT_STRNE(L"", tmpFile);
	EXPECT_EQ(0, m_Git.GetOneFile(L"HEAD", CTGitPath(L"1.enc"), tmpFile));
	EXPECT_EQ(true, CStringUtils::ReadStringFromTextFile(tmpFile, fileContents));
	EXPECT_STREQ(L"This should be encrypted...\nAnd decrypted on the fly\n", fileContents);
	::DeleteFile(tmpFile);

	fileContents.Empty();
	tmpFile = GetTempFile();
	ASSERT_STRNE(L"", tmpFile);
	EXPECT_EQ(0, m_Git.GetOneFile(L"HEAD", CTGitPath(L"2.enc"), tmpFile));
	EXPECT_EQ(true, CStringUtils::ReadStringFromTextFile(tmpFile, fileContents));
	EXPECT_STREQ(L"This should also be encrypted...\nAnd also decrypted on the fly\n", fileContents);
	::DeleteFile(tmpFile);

	EXPECT_TRUE(::DeleteFile(attributesFile));

	bool openssl10 = PathFileExists(L"openssl10");

	fileContents.Empty();
	tmpFile = GetTempFile();
	ASSERT_STRNE(L"", tmpFile);
	EXPECT_EQ(0, m_Git.GetOneFile(L"HEAD", CTGitPath(L"1.enc"), tmpFile));
	EXPECT_EQ(true, CStringUtils::ReadStringFromTextFile(tmpFile, fileContents));
	fileContents.Replace(L"\r\n", L"\n");
	if (openssl10)
		EXPECT_STREQ(L"U2FsdGVkX1/+7d6tvu8AABwbE+Xy7U4l5boTKjIgUkYHONqmYHD+0e6k35MgtUGx\ns11nq1QuKeFCW5wFWNSj1WcHg2n4W59xfnB7RkSSIDQ=\n", fileContents);
	else
		EXPECT_STREQ(L"JlEiSB71Z3+fM2/Y2lAvxck187c4O1aE7epFJHVoDYJmKNBVvHB2zIPEoTAwW2pJ\nYxWZFBoqGROkX+koseasng==\n", fileContents);
	::DeleteFile(tmpFile);

	fileContents.Empty();
	tmpFile = GetTempFile();
	ASSERT_STRNE(L"", tmpFile);
	EXPECT_EQ(0, m_Git.GetOneFile(L"HEAD", CTGitPath(L"2.enc"), tmpFile));
	EXPECT_EQ(true, CStringUtils::ReadStringFromTextFile(tmpFile, fileContents));
	fileContents.Replace(L"\r\n", L"\n");
	if (openssl10)
		EXPECT_STREQ(L"U2FsdGVkX1/+7d6tvu8AAIDDx8qi/l0qzkSMsS2YLt8tYK1oWzj8+o78fXH0/tlO\nCRVrKqTvh9eUFklY8QFYfZfj01zBkFat+4zrW+1rV4Q=\n", fileContents);
	else
		EXPECT_STREQ(L"iU6jZ5d/5XBR9BvT1s+oqF7vIxabgYETQftI27P6jWQky308ukprRuOVZNr3NSH6\nlgXwDTo+mez3JB31HVSMCA==\n", fileContents);
	::DeleteFile(tmpFile);
}

TEST_P(CBasicGitWithTestRepoBareFixture, GetOneFile)
{
	GetOneFile(m_Git);
}

static void GetBranchDescriptions(CGit& m_Git)
{
	MAP_STRING_STRING descriptions;
	EXPECT_EQ(0, m_Git.GetBranchDescriptions(descriptions));
	EXPECT_EQ(0U, descriptions.size());

	g_Git.SetConfigValue(L"branch.master.description", L"test");
	g_Git.SetConfigValue(L"branch.subdir/branch.description", L"multi\nline");

	EXPECT_EQ(0, m_Git.GetBranchDescriptions(descriptions));
	ASSERT_EQ(2U, descriptions.size());
	EXPECT_STREQ(L"test", descriptions[L"master"]);
	EXPECT_STREQ(L"multi\nline", descriptions[L"subdir/branch"]);
}

TEST_P(CBasicGitWithEmptyRepositoryFixture, GetBranchDescriptions)
{
	GetBranchDescriptions(m_Git);
}

TEST_P(CBasicGitWithEmptyBareRepositoryFixture, GetBranchDescriptions)
{
	GetBranchDescriptions(m_Git);
}

TEST_P(CBasicGitWithTestRepoFixture, Config)
{
	EXPECT_STREQ(L"", m_Git.GetConfigValue(L"not-found"));
	EXPECT_STREQ(L"default", m_Git.GetConfigValue(L"not-found", L"default"));

	EXPECT_STREQ(L"false", m_Git.GetConfigValue(L"core.bare"));
	EXPECT_STREQ(L"false", m_Git.GetConfigValue(L"core.bare", L"default-value")); // value exist, so default does not match
	EXPECT_STREQ(L"true", m_Git.GetConfigValue(L"core.ignorecase"));
	EXPECT_STREQ(L"0", m_Git.GetConfigValue(L"core.repositoryformatversion"));
	EXPECT_STREQ(L"https://example.com/git/testing", m_Git.GetConfigValue(L"remote.origin.url"));

	EXPECT_EQ(false, m_Git.GetConfigValueBool(L"not-found"));
	EXPECT_EQ(true, m_Git.GetConfigValueBool(L"not-found", true));
	EXPECT_EQ(false, m_Git.GetConfigValueBool(L"core.bare"));
	EXPECT_EQ(false, m_Git.GetConfigValueBool(L"core.bare", true)); // value exist, so default does not match
	EXPECT_EQ(false, m_Git.GetConfigValueBool(L"core.repositoryformatversion"));
	EXPECT_EQ(false, m_Git.GetConfigValueBool(L"remote.origin.url"));
	EXPECT_EQ(true, m_Git.GetConfigValueBool(L"core.ignorecase"));

	CString values[] = { L"", L" ", L"\n", L"\n\n", L"ending-with-space ", L" starting with-space", L"test1", L"some\\backslashes\\in\\it", L"with \" doublequote", L"with backslash before \\\" doublequote", L"with'quote", L"multi\nline", L"no-multi\\nline", L"new line at end\n", L"with ümlaut", L"*", L"`pwd`" };
	for (int i = 0; i < _countof(values); ++i)
	{
		SCOPED_TRACE("i=" + std::to_string(i));
		CString key;
		key.Format(L"re-read.test%d", i);
		EXPECT_EQ(0, m_Git.SetConfigValue(key, values[i]));
		EXPECT_STREQ(values[i], m_Git.GetConfigValue(key));
	}

	m_Git.SetConfigValue(L"booltest.true1", L"1");
	m_Git.SetConfigValue(L"booltest.true2", L"100");
	m_Git.SetConfigValue(L"booltest.true3", L"-2");
	m_Git.SetConfigValue(L"booltest.true4", L"yes");
	m_Git.SetConfigValue(L"booltest.true5", L"yEs");
	m_Git.SetConfigValue(L"booltest.true6", L"true");
	m_Git.SetConfigValue(L"booltest.true7", L"on");
	for (int i = 1; i <= 7; ++i)
	{
		SCOPED_TRACE("i=" + std::to_string(i));
		CString key;
		key.Format(L"booltest.true%d", i);
		EXPECT_EQ(true, m_Git.GetConfigValueBool(key));
	}
	m_Git.SetConfigValue(L"booltest.false1", L"0");
	EXPECT_EQ(false, m_Git.GetConfigValueBool(L"booltest.false1"));
	m_Git.SetConfigValue(L"booltest.false2", L"");
	EXPECT_EQ(false, m_Git.GetConfigValueBool(L"booltest.false2"));

	EXPECT_EQ(0, m_Git.GetConfigValueInt32(L"does-not-exist"));
	EXPECT_EQ(15, m_Git.GetConfigValueInt32(L"does-not-exist", 15));
	EXPECT_EQ(0, m_Git.GetConfigValueInt32(L"core.repositoryformatversion"));
	EXPECT_EQ(0, m_Git.GetConfigValueInt32(L"core.repositoryformatversion", 42)); // value exist, so default should not be returned
	EXPECT_EQ(1, m_Git.GetConfigValueInt32(L"booltest.true1"));
	EXPECT_EQ(100, m_Git.GetConfigValueInt32(L"booltest.true2"));
	EXPECT_EQ(-2, m_Git.GetConfigValueInt32(L"booltest.true3"));
	EXPECT_EQ(0, m_Git.GetConfigValueInt32(L"booltest.true4"));
	EXPECT_EQ(42, m_Git.GetConfigValueInt32(L"booltest.true4", 42));
	EXPECT_EQ(0, m_Git.GetConfigValueInt32(L"booltest.true8"));
	EXPECT_EQ(42, m_Git.GetConfigValueInt32(L"booltest.true8", 42));

	EXPECT_NE(0, m_Git.UnsetConfigValue(L"does-not-exist"));
	EXPECT_STREQ(L"false", m_Git.GetConfigValue(L"core.bare"));
	EXPECT_STREQ(L"true", m_Git.GetConfigValue(L"core.ignorecase"));
	EXPECT_EQ(0, m_Git.UnsetConfigValue(L"core.bare"));
	EXPECT_STREQ(L"default", m_Git.GetConfigValue(L"core.bare", L"default"));
	EXPECT_STREQ(L"true", m_Git.GetConfigValue(L"core.ignorecase"));

	EXPECT_EQ(0, m_Git.SetConfigValue(L"--some.bla", L"my value"));
	EXPECT_STREQ(L"my value", m_Git.GetConfigValue(L"--some.bla"));
	EXPECT_EQ(0, m_Git.UnsetConfigValue(L"--some.bla"));
	EXPECT_STREQ(L"", m_Git.GetConfigValue(L"--some.bla"));

	CString gitConfig = m_Git.m_CurrentDir + L"\\.git\\config";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(gitConfig, L"[booltest]\nistrue"));
	EXPECT_EQ(true, m_Git.GetConfigValueBool(L"booltest.istrue"));

	// test includes from %HOME% specified as ~/
	EXPECT_STREQ(L"not-found", g_Git.GetConfigValue(L"test.fromincluded", L"not-found"));
	EXPECT_EQ(0, m_Git.SetConfigValue(L"include.path", L"~/a-path-that-should-not-exist.gconfig"));
	EXPECT_STREQ(L"~/a-path-that-should-not-exist.gconfig", g_Git.GetConfigValue(L"include.path", L"not-found"));
	CString testFile = g_Git.GetHomeDirectory() + L"\\a-path-that-should-not-exist.gconfig";
	ASSERT_FALSE(PathFileExists(testFile)); // make sure we don't override a file by mistake ;)
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"[test]\nfromincluded=yeah-this-is-included\n"));
	EXPECT_STREQ(L"yeah-this-is-included", g_Git.GetConfigValue(L"test.fromincluded", L"not-found"));
	EXPECT_TRUE(::DeleteFile(testFile));
}

static void GetWorkingTreeChanges(CGit& m_Git, CAutoTempDir& m_Dir)
{
	// adding ansi2.txt (as a copy of ansi.txt) produces a warning
	m_Git.SetConfigValue(L"core.autocrlf", L"false");

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");

	CTGitPathList filter(CTGitPath(L"copy"));

	// no changes
	CTGitPathList list;
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	EXPECT_TRUE(list.IsEmpty());
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	EXPECT_TRUE(list.IsEmpty());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter));
	EXPECT_TRUE(list.IsEmpty());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);

	// untracked file
	CString testFile = m_Git.m_CurrentDir + L"\\untracked-file.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"*.enc filter=openssl\n"));
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	EXPECT_TRUE(list.IsEmpty());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	EXPECT_TRUE(list.IsEmpty());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter));
	EXPECT_TRUE(list.IsEmpty());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);

	// untracked file in sub-directory
	testFile = m_Git.m_CurrentDir + L"\\copy\\untracked-file.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"*.enc filter=openssl\n"));
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	EXPECT_TRUE(list.IsEmpty());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	EXPECT_TRUE(list.IsEmpty());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter));
	EXPECT_TRUE(list.IsEmpty());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	EXPECT_TRUE(list.IsEmpty());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	EXPECT_TRUE(list.IsEmpty());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);

	// modified file in sub-directory
	testFile = m_Git.m_CurrentDir + L"\\copy\\utf8-nobom.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"*.enc filter=openssl\n"));
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[1].m_stagingStatus);

	// two modified files, one in root and one in sub-directory
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	testFile = m_Git.m_CurrentDir + L"\\utf8-bom.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"*.enc filter=openssl\n"));
	testFile = m_Git.m_CurrentDir + L"\\copy\\utf8-nobom.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"*.enc filter=openssl\n"));
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"utf8-bom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_STREQ(L"1", list[1].m_StatAdd);
	EXPECT_STREQ(L"9", list[1].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"utf8-bom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[1].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(3, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_STREQ(L"utf8-bom.txt", list[2].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[2].m_Action);
	EXPECT_FALSE(list[2].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[1].m_stagingStatus);

	// Staged modified file
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	testFile = m_Git.m_CurrentDir + L"\\utf8-nobom.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"*.enc filter=openssl\n"));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add utf8-nobom.txt");
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"utf8-nobom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_STREQ(L"1", list[1].m_StatAdd);
	EXPECT_STREQ(L"9", list[1].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false, true));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"utf8-nobom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_STREQ(L"1", list[1].m_StatAdd);
	EXPECT_STREQ(L"9", list[1].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"utf8-nobom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_STREQ(L"1", list[1].m_StatAdd);
	EXPECT_STREQ(L"9", list[1].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);

	// Staged modified file in subfolder
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	testFile = m_Git.m_CurrentDir + L"\\copy\\utf8-nobom.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"*.enc filter=openssl\n"));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add copy/utf8-nobom.txt");
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);

	// Modified file modified after staging
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	testFile = m_Git.m_CurrentDir + L"\\copy\\utf8-nobom.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"*.enc filter=openssl\n"));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add copy/utf8-nobom.txt");
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"now with different content after staging"));
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::PartiallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_STREQ(L"1", list[1].m_StatAdd);
	EXPECT_STREQ(L"9", list[1].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::PartiallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_STREQ(L"1", list[1].m_StatAdd);
	EXPECT_STREQ(L"9", list[1].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"copy/utf8-nobom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_STREQ(L"1", list[1].m_StatAdd);
	EXPECT_STREQ(L"9", list[1].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::PartiallyStaged, list[1].m_stagingStatus);

	// Missing file
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	EXPECT_TRUE(::DeleteFile(m_Dir.GetTempDir()+L"\\copy\\ansi.txt"));
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MISSING, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MISSING, list[0].m_Action);
	EXPECT_STREQ(L"0", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MISSING, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MISSING, list[0].m_Action);
	EXPECT_STREQ(L"0", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MISSING, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"copy/ansi.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MISSING, list[1].m_Action);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MISSING, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MISSING, list[0].m_Action);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MISSING, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MISSING, list[0].m_Action);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MISSING, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MISSING, list[0].m_Action);
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MISSING, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"copy/ansi.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MISSING, list[1].m_Action);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MISSING, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"copy/ansi.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MISSING, list[1].m_Action);
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[1].m_stagingStatus);

	// deleted file, also deleted in index
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe rm copy/ansi.txt");
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_STREQ(L"0", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_STREQ(L"0", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"copy/ansi.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[1].m_Action);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"copy/ansi.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[1].m_Action);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"copy/ansi.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[1].m_Action);
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);

	// file deleted in index, but still on disk
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe rm --cached copy/ansi.txt");
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_STREQ(L"0", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_STREQ(L"0", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/ansi.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[1].m_Action);
	EXPECT_STREQ(L"0", list[1].m_StatAdd);
	EXPECT_STREQ(L"9", list[1].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/ansi.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"copy/ansi.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);

	// file deleted in index, but still on disk, but modified
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe rm --cached copy/ansi.txt");
	testFile = m_Git.m_CurrentDir + L"\\copy\\ansi.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"*.enc filter=openssl\n"));
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_STREQ(L"0", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_STREQ(L"0", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/ansi.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[1].m_Action);
	EXPECT_STREQ(L"0", list[1].m_StatAdd);
	EXPECT_STREQ(L"9", list[1].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/ansi.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_DELETED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"copy/ansi.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);

	// renamed file in same folder (root)
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe mv ansi.txt änsi2.txt");
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"änsi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_STREQ(L"0", list[0].m_StatAdd);
	EXPECT_STREQ(L"0", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"änsi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"änsi2.txt", list[1].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[1].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[1].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false, true));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"änsi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"änsi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"änsi2.txt", list[1].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[1].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"änsi2.txt", list[1].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[1].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);

	// renamed file in same folder (subfolder)
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe mv copy/ansi.txt copy/ansi2.txt");
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/ansi2.txt", list[1].GetGitPathString());
	EXPECT_STREQ(L"copy/ansi.txt", list[1].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"copy/ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/ansi2.txt", list[1].GetGitPathString());
	EXPECT_STREQ(L"copy/ansi.txt", list[1].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"copy/ansi2.txt", list[1].GetGitPathString());
	EXPECT_STREQ(L"copy/ansi.txt", list[1].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);

	// renamed file in same folder (root) and modified file (without staging)
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe mv ansi.txt änsi2.txt");
	testFile = m_Git.m_CurrentDir + L"\\änsi2.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"lkjglkäöfdg\nfgdjsäkglsfdg\nöäöü45g\nfdgi & §$ % &hfdsgä\nä#äf34öööäß€9875oe\nöäSOMETHINGELSEmfdg\n€fgfdsg\n45\näü\n"));
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"änsi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	//EXPECT_STREQ(L"9", list[0].m_StatAdd);
	//EXPECT_STREQ(L"0", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"änsi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	//EXPECT_STREQ(L"9", list[0].m_StatAdd);
	//EXPECT_STREQ(L"0", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::PartiallyStaged, list[0].m_stagingStatus);
	//EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"änsi2.txt", list[1].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[1].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[1].m_Action);
	//EXPECT_STREQ(L"9", list[1].m_StatAdd);
	//EXPECT_STREQ(L"0", list[1].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false, true));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"änsi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"änsi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::PartiallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"änsi2.txt", list[1].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[1].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"änsi2.txt", list[1].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[1].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::PartiallyStaged, list[1].m_stagingStatus);

	// renamed file in same folder (root) and modified file (staged all changes)
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe mv ansi.txt änsi2.txt");
	testFile = m_Git.m_CurrentDir + L"\\änsi2.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"lkjglkäöfdg\nfgdjsäkglsfdg\nöäöü45g\nfdgi & §$ % &hfdsgä\nä#äf34öööäß€9875oe\nöäSOMETHINGELSEmfdg\n€fgfdsg\n45\näü\n"));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add änsi2.txt");
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_STREQ(L"0", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"änsi2.txt", list[1].GetGitPathString());
	EXPECT_STREQ(L"", list[1].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
	EXPECT_STREQ(L"0", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_STREQ(L"0", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"änsi2.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
	EXPECT_STREQ(L"9", list[1].m_StatAdd);
	EXPECT_STREQ(L"0", list[1].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(3, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_STREQ(L"0", list[0].m_StatAdd);
	EXPECT_STREQ(L"9", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"ascii.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_STREQ(L"2", list[1].m_StatAdd);
	EXPECT_STREQ(L"2", list[1].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_STREQ(L"änsi2.txt", list[2].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[2].m_Action);
	EXPECT_STREQ(L"9", list[2].m_StatAdd);
	EXPECT_STREQ(L"0", list[2].m_StatDel);
	EXPECT_FALSE(list[2].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false, true));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"änsi2.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"änsi2.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(3, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"ascii.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_STREQ(L"änsi2.txt", list[2].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[2].m_Action);
	EXPECT_FALSE(list[2].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(3, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED | CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_DELETED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"ascii.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);
	EXPECT_STREQ(L"änsi2.txt", list[2].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[2].m_Action);
	EXPECT_FALSE(list[2].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[2].m_stagingStatus);

	// added and staged new file
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	testFile = m_Git.m_CurrentDir + L"\\copy\\test-file.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"*.enc filter=openssl\n"));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add copy/test-file.txt");
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"copy/test-file.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"0", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"copy/test-file.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"0", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/test-file.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
	EXPECT_STREQ(L"1", list[1].m_StatAdd);
	EXPECT_STREQ(L"0", list[1].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"copy/test-file.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"copy/test-file.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"copy/test-file.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/test-file.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"copy/test-file.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);

	// added and staged new file, then modified without staging
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	testFile = m_Git.m_CurrentDir + L"\\copy\\test-file.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"*.enc filter=openssl\n"));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add copy/test-file.txt");
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"something else\n"));
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"copy/test-file.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"0", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"copy/test-file.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"0", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::PartiallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"2", list[0].m_StatAdd);
	EXPECT_STREQ(L"2", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/test-file.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
	EXPECT_STREQ(L"1", list[1].m_StatAdd);
	EXPECT_STREQ(L"0", list[1].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"copy/test-file.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"copy/test-file.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"copy/test-file.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::PartiallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/test-file.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"copy/test-file.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::PartiallyStaged, list[1].m_stagingStatus);

	// file copied and staged
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	testFile = m_Git.m_CurrentDir + L"\\ansi.txt";
	EXPECT_TRUE(CopyFile(m_Git.m_CurrentDir + L"\\ansi.txt", m_Git.m_CurrentDir + L"\\ansi2.txt", TRUE));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add ansi2.txt");
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ansi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_STREQ(L"9", list[0].m_StatAdd);
	EXPECT_STREQ(L"0", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ansi2.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ansi2.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"ascii.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false, true));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ansi2.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ansi2.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ansi2.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"ascii.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ansi2.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"ascii.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);

	// file renamed + moved to sub-folder
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe mv ansi.txt copy/ansi2.txt");
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/ansi2.txt", list[1].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[1].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false)); // TODO: due to filter restrictions we cannot detect the rename here
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi2.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action); // TODO
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false, true)); // TODO: due to filter restrictions we cannot detect the rename here
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi2.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action); // TODO
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi2.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false)); // TODO: due to filter restrictions we cannot detect the rename here
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi2.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action); // TODO
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true)); // TODO: due to filter restrictions we cannot detect the rename here
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"copy/ansi2.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action); // TODO
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"copy/ansi2.txt", list[1].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[1].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED | CTGitPath::LOGACTIONS_REPLACED, list.GetAction());
	EXPECT_STREQ(L"ascii.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"copy/ansi2.txt", list[1].GetGitPathString());
	EXPECT_STREQ(L"ansi.txt", list[1].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_REPLACED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);

	// conflicting files
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe merge forconflict");
	EXPECT_GIT_RUN_FAIL(1, m_Git, L"git.exe merge simple-conflict");
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"", list[0].GetGitOldPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"6", list[0].m_StatAdd);
	EXPECT_STREQ(L"0", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(7, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"utf16-be-bom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_STREQ(L"utf16-be-nobom.txt", list[2].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[2].m_Action);
	EXPECT_FALSE(list[2].IsDirectory());
	EXPECT_STREQ(L"utf16-le-bom.txt", list[3].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[3].m_Action);
	EXPECT_FALSE(list[3].IsDirectory());
	EXPECT_STREQ(L"utf16-le-nobom.txt", list[4].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[4].m_Action);
	EXPECT_FALSE(list[4].IsDirectory());
	EXPECT_STREQ(L"utf8-bom.txt", list[5].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[5].m_Action);
	EXPECT_FALSE(list[5].IsDirectory());
	EXPECT_STREQ(L"utf8-nobom.txt", list[6].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[6].m_Action);
	EXPECT_FALSE(list[6].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false, true));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, false, true));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true));
	ASSERT_EQ(7, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"utf16-be-bom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_STREQ(L"utf16-be-nobom.txt", list[2].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[2].m_Action);
	EXPECT_FALSE(list[2].IsDirectory());
	EXPECT_STREQ(L"utf16-le-bom.txt", list[3].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[3].m_Action);
	EXPECT_FALSE(list[3].IsDirectory());
	EXPECT_STREQ(L"utf16-le-nobom.txt", list[4].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[4].m_Action);
	EXPECT_FALSE(list[4].IsDirectory());
	EXPECT_STREQ(L"utf8-bom.txt", list[5].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[5].m_Action);
	EXPECT_FALSE(list[5].IsDirectory());
	EXPECT_STREQ(L"utf8-nobom.txt", list[6].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[6].m_Action);
	EXPECT_FALSE(list[6].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, &filter, true, true));
	ASSERT_EQ(7, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"utf16-be-bom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);
	EXPECT_STREQ(L"utf16-be-nobom.txt", list[2].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[2].m_Action);
	EXPECT_FALSE(list[2].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[2].m_stagingStatus);
	EXPECT_STREQ(L"utf16-le-bom.txt", list[3].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[3].m_Action);
	EXPECT_FALSE(list[3].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[3].m_stagingStatus);
	EXPECT_STREQ(L"utf16-le-nobom.txt", list[4].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[4].m_Action);
	EXPECT_FALSE(list[4].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[4].m_stagingStatus);
	EXPECT_STREQ(L"utf8-bom.txt", list[5].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[5].m_Action);
	EXPECT_FALSE(list[5].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[5].m_stagingStatus);
	EXPECT_STREQ(L"utf8-nobom.txt", list[6].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[6].m_Action);
	EXPECT_FALSE(list[6].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[6].m_stagingStatus);
}

TEST_P(CBasicGitWithTestRepoFixture, GetWorkingTreeChanges_DeleteModifyConflict_DeletedRemotely)
{
	if (GetParam() != 0)
		return;

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q forconflict");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe rm ansi.txt");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe commit -m \"Prepare conflict case\"");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q simple-conflict");
	EXPECT_GIT_RUN_FAIL(1, m_Git, L"git.exe merge forconflict");

	CTGitPathList filter(CTGitPath(L"copy"));

	CTGitPathList list;
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(7, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"0", list[0].m_StatAdd);
	EXPECT_STREQ(L"0", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"utf16-be-bom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_STREQ(L"-", list[1].m_StatAdd);
	EXPECT_STREQ(L"-", list[1].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_STREQ(L"utf16-be-nobom.txt", list[2].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[2].m_Action);
	EXPECT_STREQ(L"-", list[2].m_StatAdd);
	EXPECT_STREQ(L"-", list[2].m_StatDel);
	EXPECT_FALSE(list[2].IsDirectory());
	EXPECT_STREQ(L"utf16-le-bom.txt", list[3].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[3].m_Action);
	EXPECT_STREQ(L"-", list[3].m_StatAdd);
	EXPECT_STREQ(L"-", list[3].m_StatDel);
	EXPECT_FALSE(list[3].IsDirectory());
	EXPECT_STREQ(L"utf16-le-nobom.txt", list[4].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[4].m_Action);
	EXPECT_STREQ(L"-", list[4].m_StatAdd);
	EXPECT_STREQ(L"-", list[4].m_StatDel);
	EXPECT_FALSE(list[4].IsDirectory());
	EXPECT_STREQ(L"utf8-bom.txt", list[5].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[5].m_Action);
	EXPECT_STREQ(L"6", list[5].m_StatAdd);
	EXPECT_STREQ(L"6", list[5].m_StatDel);
	EXPECT_FALSE(list[5].IsDirectory());
	EXPECT_STREQ(L"utf8-nobom.txt", list[6].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[6].m_Action);
	EXPECT_STREQ(L"3", list[6].m_StatAdd);
	EXPECT_STREQ(L"3", list[6].m_StatDel);
	EXPECT_FALSE(list[6].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(7, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"1", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"utf16-be-bom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_STREQ(L"-", list[1].m_StatAdd);
	EXPECT_STREQ(L"-", list[1].m_StatDel);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_STREQ(L"utf16-be-nobom.txt", list[2].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[2].m_Action);
	EXPECT_STREQ(L"-", list[2].m_StatAdd);
	EXPECT_STREQ(L"-", list[2].m_StatDel);
	EXPECT_FALSE(list[2].IsDirectory());
	EXPECT_STREQ(L"utf16-le-bom.txt", list[3].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[3].m_Action);
	EXPECT_STREQ(L"-", list[3].m_StatAdd);
	EXPECT_STREQ(L"-", list[3].m_StatDel);
	EXPECT_FALSE(list[3].IsDirectory());
	EXPECT_STREQ(L"utf16-le-nobom.txt", list[4].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[4].m_Action);
	EXPECT_FALSE(list[4].IsDirectory());
	EXPECT_STREQ(L"utf8-bom.txt", list[5].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[5].m_Action);
	EXPECT_FALSE(list[5].IsDirectory());
	EXPECT_STREQ(L"utf8-nobom.txt", list[6].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[6].m_Action);
	EXPECT_FALSE(list[6].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false, true));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true));
	ASSERT_EQ(7, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"utf16-be-bom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_STREQ(L"utf16-be-nobom.txt", list[2].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[2].m_Action);
	EXPECT_FALSE(list[2].IsDirectory());
	EXPECT_STREQ(L"utf16-le-bom.txt", list[3].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[3].m_Action);
	EXPECT_FALSE(list[3].IsDirectory());
	EXPECT_STREQ(L"utf16-le-nobom.txt", list[4].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[4].m_Action);
	EXPECT_FALSE(list[4].IsDirectory());
	EXPECT_STREQ(L"utf8-bom.txt", list[5].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[5].m_Action);
	EXPECT_FALSE(list[5].IsDirectory());
	EXPECT_STREQ(L"utf8-nobom.txt", list[6].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[6].m_Action);
	EXPECT_FALSE(list[6].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true, true));
	ASSERT_EQ(7, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"utf16-be-bom.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);
	EXPECT_STREQ(L"utf16-be-nobom.txt", list[2].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[2].m_Action);
	EXPECT_FALSE(list[2].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[2].m_stagingStatus);
	EXPECT_STREQ(L"utf16-le-bom.txt", list[3].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[3].m_Action);
	EXPECT_FALSE(list[3].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[3].m_stagingStatus);
	EXPECT_STREQ(L"utf16-le-nobom.txt", list[4].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[4].m_Action);
	EXPECT_FALSE(list[4].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[4].m_stagingStatus);
	EXPECT_STREQ(L"utf8-bom.txt", list[5].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[5].m_Action);
	EXPECT_FALSE(list[5].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[5].m_stagingStatus);
	EXPECT_STREQ(L"utf8-nobom.txt", list[6].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[6].m_Action);
	EXPECT_FALSE(list[6].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[6].m_stagingStatus);
}

TEST_P(CBasicGitWithTestRepoFixture, GetWorkingTreeChanges)
{
	if (GetParam() != 0)
		return;

	GetWorkingTreeChanges(m_Git, m_Dir);
}

TEST_P(CBasicGitWithTestSHA256RepoFixture, GetWorkingTreeChanges)
{
	if (GetParam() != 0)
		return;

	GetWorkingTreeChanges(m_Git, m_Dir);
}

static void GetWorkingTreeChanges_DeleteModifyConflict_DeletedLocally(CGit& m_Git)
{
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q forconflict");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe rm ansi.txt");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe commit -m \"Prepare conflict case\"");
	EXPECT_GIT_RUN_FAIL(1, m_Git, L"git.exe merge simple-conflict");

	CTGitPathList filter(CTGitPath(L"copy"));

	CTGitPathList list;
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_ADDED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	//EXPECT_STREQ(L"9", list[0].m_StatAdd);
	//EXPECT_STREQ(L"0", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, true, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"4", list[0].m_StatAdd);
	EXPECT_STREQ(L"4", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false, true));
	ASSERT_EQ(0, list.GetCount());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_STREQ(L"0", list[0].m_StatAdd);
	EXPECT_STREQ(L"0", list[0].m_StatDel);
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED, list.GetAction());
	EXPECT_STREQ(L"ansi.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED, list[0].m_Action);
	EXPECT_STREQ(L"0", list[0].m_StatAdd);
	EXPECT_STREQ(L"0", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[0].m_stagingStatus);
}

TEST_P(CBasicGitWithTestRepoFixture, GetWorkingTreeChanges_DeleteModifyConflict_DeletedLocally)
{
	if (GetParam() != 0)
		return;
	GetWorkingTreeChanges_DeleteModifyConflict_DeletedLocally(m_Git);
}

TEST_P(CBasicGitWithTestSHA256RepoFixture, GetWorkingTreeChanges_DeleteModifyConflict_DeletedLocally)
{
	if (GetParam() != 0)
		return;
	GetWorkingTreeChanges_DeleteModifyConflict_DeletedLocally(m_Git);
}

static void EmptyRepo_GetWorkingTreeChanges(CGit& m_Git, CAutoTempDir& m_Dir)
{
	CTGitPathList list;
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	EXPECT_TRUE(list.IsEmpty());

	CString testFile = m_Dir.GetTempDir() + L"\\test.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"this is testing file."));
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	EXPECT_TRUE(list.IsEmpty());
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add test.txt");
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	// EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction()); // we do not care here for the list action, as its only used in GitLogListBase and there we re-calculate it in AsyncDiffThread
	EXPECT_STREQ(L"test.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_STREQ(L"", list[0].m_StatAdd); // TODO: right now no numstat is parsed
	EXPECT_STREQ(L"", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	// EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction()); // we do not care here for the list action, as its only used in GitLogListBase and there we re-calculate it in AsyncDiffThread
	EXPECT_STREQ(L"test.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, false, true));
	ASSERT_EQ(1, list.GetCount());
	// EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction()); // we do not care here for the list action, as its only used in GitLogListBase and there we re-calculate it in AsyncDiffThread
	EXPECT_STREQ(L"test.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);

	CTGitPathList filter(CTGitPath(L"copy"));
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter));
	ASSERT_EQ(1, list.GetCount());
	// EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction()); // we do not care here for the list action, as its only used in GitLogListBase and there we re-calculate it in AsyncDiffThread
	EXPECT_STREQ(L"test.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true, true));
	ASSERT_EQ(1, list.GetCount());
	// EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction()); // we do not care here for the list action, as its only used in GitLogListBase and there we re-calculate it in AsyncDiffThread
	EXPECT_STREQ(L"test.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false, true));
	ASSERT_EQ(1, list.GetCount());
	// EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction()); // we do not care here for the list action, as its only used in GitLogListBase and there we re-calculate it in AsyncDiffThread
	EXPECT_STREQ(L"test.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);

	list.Clear();
	EXPECT_TRUE(::CreateDirectory(m_Dir.GetTempDir() + L"\\copy", nullptr));
	testFile = m_Dir.GetTempDir() + L"\\copy\\test2.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"this is another testing file."));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add copy/test2.txt");
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter));
	ASSERT_EQ(2, list.GetCount());
	// EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction()); // we do not care here for the list action, as its only used in GitLogListBase and there we re-calculate it in AsyncDiffThread
	EXPECT_STREQ(L"copy/test2.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"test.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	// EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction()); // we do not care here for the list action, as its only used in GitLogListBase and there we re-calculate it in AsyncDiffThread
	EXPECT_STREQ(L"copy/test2.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"test.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false, true));
	ASSERT_EQ(2, list.GetCount());
	// EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction()); // we do not care here for the list action, as its only used in GitLogListBase and there we re-calculate it in AsyncDiffThread
	EXPECT_STREQ(L"copy/test2.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"test.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);

	// file modified after staging
	list.Clear();
	testFile = m_Dir.GetTempDir() + L"\\copy\\test2.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"different content now"));
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter));
	ASSERT_EQ(2, list.GetCount());
	// EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction()); // we do not care here for the list action, as its only used in GitLogListBase and there we re-calculate it in AsyncDiffThread
	EXPECT_STREQ(L"copy/test2.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_STREQ(L"test.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, true, true));
	ASSERT_EQ(2, list.GetCount());
	// EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction()); // we do not care here for the list action, as its only used in GitLogListBase and there we re-calculate it in AsyncDiffThread
	EXPECT_STREQ(L"copy/test2.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::PartiallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"test.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, &filter, false, true));
	ASSERT_EQ(2, list.GetCount());
	// EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction()); // we do not care here for the list action, as its only used in GitLogListBase and there we re-calculate it in AsyncDiffThread
	EXPECT_STREQ(L"copy/test2.txt", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_FALSE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::PartiallyStaged, list[0].m_stagingStatus);
	EXPECT_STREQ(L"test.txt", list[1].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
	EXPECT_FALSE(list[1].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyStaged, list[1].m_stagingStatus);
}

TEST_P(CBasicGitWithEmptyRepositoryFixture, GetWorkingTreeChanges)
{
	if (GetParam() != 0)
		return;

	EmptyRepo_GetWorkingTreeChanges(m_Git, m_Dir);
}

TEST_P(CBasicGitWithEmptySHA256RepositoryFixture, GetWorkingTreeChanges)
{
	EmptyRepo_GetWorkingTreeChanges(m_Git, m_Dir);
}

static int DoSubmodule(const CString& cmd, CGit& git, const CString& submoduleDir, CString& output)
{
	output.Empty();
	CString old = git.m_CurrentDir;
	SCOPE_EXIT { git.m_CurrentDir = old; };
	git.m_CurrentDir = submoduleDir;
	return git.Run(cmd, &output, CP_UTF8);
}

TEST_P(CBasicGitWithSubmoduleRepositoryFixture, GetWorkingTreeChanges_Submodules)
{
	if (GetParam() != 0)
		return;

	CTGitPathList list;

	CString resourcesDir;
	ASSERT_TRUE(GetResourcesDir(resourcesDir));
	CString submoduleDir = m_Dir.GetTempDir() + L"\\submodule";
	ASSERT_TRUE(CreateDirectory(submoduleDir, nullptr));
	ASSERT_TRUE(CreateDirectory(submoduleDir + L"\\.git", nullptr));
	CString repoDir = resourcesDir + L"\\git-repo1";
	CopyRecursively(repoDir, submoduleDir + L"\\.git");

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");

	// test for clean repo which contains an unrelated git submodule
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	EXPECT_TRUE(list.IsEmpty());

	// test for added, uncommitted submodule
	EXPECT_GIT_RUN_OK_NO_OUTPUTCHECK(m_Git, L"git.exe add submodule");
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	// EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction()); // we do not care here for the list action, as its only used in GitLogListBase and there we re-calculate it in AsyncDiffThread
	EXPECT_STREQ(L"submodule", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"0", list[0].m_StatDel);
	EXPECT_TRUE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	// EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list.GetAction()); // we do not care here for the list action, as its only used in GitLogListBase and there we re-calculate it in AsyncDiffThread
	EXPECT_STREQ(L"submodule", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"0", list[0].m_StatDel);
	EXPECT_TRUE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::PartiallyStaged, list[0].m_stagingStatus);

	// cleanup
	CAutoTempDir::DeleteDirectoryRecursive(submoduleDir);
	submoduleDir = m_Dir.GetTempDir() + L"\\something";

	// test for unchanged submodule
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard branch1");
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(0, list.GetCount());

	// test for unchanged submodule with checkout out files
	ASSERT_TRUE(CreateDirectory(submoduleDir + L"\\.git", nullptr));
	CopyRecursively(repoDir, submoduleDir + L"\\.git");
	CString output;
	EXPECT_EQ(0, DoSubmodule(L"git.exe reset --hard 49ecdfff36bfe2b9b499b33e5034f427e2fa54dd", m_Git, submoduleDir, output)) << output;
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(0, list.GetCount());

	// test for changed submodule
	EXPECT_EQ(0, DoSubmodule(L"git.exe reset --hard HEAD~1", m_Git, submoduleDir, output)) << output;
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_STREQ(L"something", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"1", list[0].m_StatDel);
	EXPECT_TRUE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_STREQ(L"something", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"1", list[0].m_StatDel);
	EXPECT_TRUE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[0].m_stagingStatus);

	// test for modify-delete conflict (deleted remote)
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --force branch1");
	EXPECT_GIT_RUN_FAIL(1, m_Git, L"git.exe merge deleted");
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_STREQ(L"something", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"1", list[0].m_StatDel);
	EXPECT_TRUE(list[0].IsDirectory());
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_STREQ(L"something", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"1", list[0].m_StatDel);
	EXPECT_TRUE(list[0].IsDirectory());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[0].m_stagingStatus);

	// test for modify-delete conflict (deleted locally)
	CAutoTempDir::DeleteDirectoryRecursive(submoduleDir);
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --force deleted");
	EXPECT_GIT_RUN_FAIL(1, m_Git, L"git.exe merge branch1");
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_STREQ(L"something", list[0].GetGitPathString());
	if (m_Git.ms_LastMsysGitVersion < ConvertVersionToInt(2, 34, 0)) {
		EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MISSING, list[0].m_Action);
		EXPECT_FALSE(list[0].IsDirectory()); // neither file nor directory is in filesystem
	}
	else
	{
		EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
		EXPECT_STREQ(L"1", list[0].m_StatAdd);
		EXPECT_STREQ(L"0", list[0].m_StatDel);
		EXPECT_TRUE(list[0].IsDirectory()); // now a directory is in filesystem
	}
	list.Clear();
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr, true, true));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_STREQ(L"something", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::StagingStatus::TotallyUnstaged, list[0].m_stagingStatus);
	if (m_Git.ms_LastMsysGitVersion < ConvertVersionToInt(2, 34, 0)) {
		EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MISSING, list[0].m_Action);
		EXPECT_FALSE(list[0].IsDirectory()); // neither file nor directory is in filesystem
	}
	else
	{
		EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_ADDED, list[0].m_Action);
		EXPECT_STREQ(L"1", list[0].m_StatAdd);
		EXPECT_STREQ(L"0", list[0].m_StatDel);
		EXPECT_TRUE(list[0].IsDirectory()); // now a directory is in filesystem
	}

	// test for merge conflict submodule/file (local submodule, remote file)
	CAutoTempDir::DeleteDirectoryRecursive(submoduleDir);
	DeleteFile(submoduleDir);
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --force branch1");
	EXPECT_GIT_RUN_FAIL(1, m_Git, L"git.exe merge file");
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	if (m_Git.ms_LastMsysGitVersion < ConvertVersionToInt(2, 34, 0))
		ASSERT_EQ(1, list.GetCount());
	else
		ASSERT_EQ(2, list.GetCount());
	EXPECT_STREQ(L"something", list[0].GetGitPathString());
	if (m_Git.ms_LastMsysGitVersion < ConvertVersionToInt(2, 34, 0) && (m_Git.ms_bCygwinGit || m_Git.ms_bMsys2Git))
	{
		EXPECT_TRUE(output.Find(L"error: failed to create path") > 0);
		EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED, list[0].m_Action);
		EXPECT_TRUE(list[0].IsDirectory()); // folder is in filesystem
	}
	else if (m_Git.ms_LastMsysGitVersion < ConvertVersionToInt(2, 34, 0))
	{
		EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
		EXPECT_FALSE(list[0].IsDirectory()); // file is in filesystem
	}
	else
	{
		EXPECT_STREQ(L"something", list[0].GetGitPathString());
		EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED, list[0].m_Action);
		EXPECT_STREQ(L"0", list[0].m_StatAdd);
		EXPECT_STREQ(L"0", list[0].m_StatDel);
		EXPECT_TRUE(list[0].IsDirectory()); // directory is in filesystem
		EXPECT_STREQ(L"something~file", list[1].GetGitPathString());
		EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
		EXPECT_STREQ(L"1", list[1].m_StatAdd);
		EXPECT_STREQ(L"0", list[1].m_StatDel);
		EXPECT_FALSE(list[1].IsDirectory()); // alternative file is in filesystem
	}

	// test for merge conflict submodule/file (remote submodule, local file)
	CAutoTempDir::DeleteDirectoryRecursive(submoduleDir);
	DeleteFile(submoduleDir);
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --force file");
	EXPECT_GIT_RUN_FAIL(1, m_Git, L"git.exe merge branch1");
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	if (m_Git.ms_LastMsysGitVersion < ConvertVersionToInt(2, 34, 0))
		ASSERT_EQ(1, list.GetCount());
	else
		ASSERT_EQ(2, list.GetCount());
	EXPECT_STREQ(L"something", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"1", list[0].m_StatDel);
	if (m_Git.ms_LastMsysGitVersion < ConvertVersionToInt(2, 34, 0))
		EXPECT_FALSE(list[0].IsDirectory()); // file is in filesystem
	else
	{
		EXPECT_TRUE(list[0].IsDirectory()); // directory is in filesystem
		EXPECT_STREQ(L"something~HEAD", list[1].GetGitPathString());
		EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_ADDED, list[1].m_Action);
		EXPECT_STREQ(L"1", list[1].m_StatAdd);
		EXPECT_STREQ(L"0", list[1].m_StatDel);
		EXPECT_FALSE(list[1].IsDirectory()); // alternative file is in filesystem
	}

	// test for simple merge conflict
	DeleteFile(submoduleDir);
	CAutoTempDir::DeleteDirectoryRecursive(submoduleDir); // delete .git folder so that we get a simple merge conflict!
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --force branch1");
	EXPECT_GIT_RUN_FAIL(1, m_Git, L"git.exe merge branch2");
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_STREQ(L"something", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_UNMERGED | CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"1", list[0].m_StatDel);
	EXPECT_TRUE(list[0].IsDirectory());

	// test for submodule to file
	DeleteFile(submoduleDir);
	CAutoTempDir::DeleteDirectoryRecursive(submoduleDir);
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --force branch1");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe rm -rf something");
	ASSERT_TRUE(CStringUtils::WriteStringToTextFile(submoduleDir, L"something"));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add something");
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_STREQ(L"something", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"1", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());

	// test for file to submodule
	DeleteFile(submoduleDir);
	CAutoTempDir::DeleteDirectoryRecursive(submoduleDir);
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --force file");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe rm something");
	ASSERT_TRUE(CreateDirectory(submoduleDir, nullptr));
	ASSERT_TRUE(CreateDirectory(submoduleDir + L"\\.git", nullptr));
	CopyRecursively(repoDir, submoduleDir + L"\\.git");
	EXPECT_EQ(0, DoSubmodule(L"git.exe reset --hard 49ecdfff36bfe2b9b499b33e5034f427e2fa54dd", m_Git, submoduleDir, output)) << output;
	EXPECT_STRNE(L"", output);
	EXPECT_GIT_RUN_OK_NO_OUTPUTCHECK(m_Git, L"git.exe add something");
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	ASSERT_EQ(1, list.GetCount());
	EXPECT_STREQ(L"something", list[0].GetGitPathString());
	EXPECT_EQ(CTGitPath::LOGACTIONS_MODIFIED, list[0].m_Action);
	EXPECT_STREQ(L"1", list[0].m_StatAdd);
	EXPECT_STREQ(L"1", list[0].m_StatDel);
	EXPECT_FALSE(list[0].IsDirectory());
}

TEST_P(CBasicGitWithTestRepoFixture, GetWorkingTreeChanges_RefreshGitIndex)
{
	if (GetParam() != 0)
		return;

	// adding ansi2.txt (as a copy of ansi.txt) produces a warning
	m_Git.SetConfigValue(L"core.autocrlf", L"false");

	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");

	CTGitPathList list;
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	EXPECT_TRUE(list.IsEmpty());

	// touch file
	HANDLE handle = CreateFile(m_Git.m_CurrentDir + L"\\ascii.txt", GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	ASSERT_NE(handle, INVALID_HANDLE_VALUE);
	FILETIME ft;
	EXPECT_EQ(TRUE, GetFileTime(handle, nullptr, nullptr, &ft));
	ft.dwLowDateTime -= 1000 * 60 * 1000;
	EXPECT_NE(0, SetFileTime(handle, nullptr, nullptr, &ft));
	CloseHandle(handle);

	// START: this is the undesired behavior
	// this test is just there so we notice when this change somehow
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	if (m_Git.ms_bCygwinGit || m_Git.ms_bMsys2Git)
		EXPECT_EQ(0, list.GetCount());
	else
		EXPECT_EQ(1, list.GetCount());
	list.Clear();
	// END: this is the undesired behavior

	m_Git.RefreshGitIndex(); // without this GetWorkingTreeChanges might report this file as modified (if no msys or cygwin hack is on)
	EXPECT_EQ(0, m_Git.GetWorkingTreeChanges(list, false, nullptr));
	EXPECT_EQ(0, list.GetCount());
}

TEST_P(CBasicGitWithTestRepoFixture, GetBisectTerms)
{
	CString good, bad;

	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe bisect start");
	m_Git.GetBisectTerms(&good, &bad);
	EXPECT_STREQ(L"good", good);
	EXPECT_STREQ(L"bad", bad);

	good.Empty();
	bad.Empty();
	m_Git.GetBisectTerms(&good, &bad);
	EXPECT_STREQ(L"good", good);
	EXPECT_STREQ(L"bad", bad);

	EXPECT_GIT_RUN_OK_NO_OUTPUTCHECK(m_Git, L"git.exe bisect reset");

	if (m_Git.GetGitVersion(nullptr, nullptr) < 0x02070000)
		return;

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe bisect start --term-good=original --term-bad=changed");
	m_Git.GetBisectTerms(&good, &bad);
	EXPECT_STREQ(L"original", good);
	EXPECT_STREQ(L"changed", bad);

	EXPECT_GIT_RUN_OK_NO_OUTPUTCHECK(m_Git, L"git.exe bisect reset");
}

static void GetRefsCommitIsOn(CGit& m_Git, GIT_HASH_TYPE hashType)
{
	STRING_VECTOR list;
	EXPECT_EQ(0, m_Git.GetRefsCommitIsOn(list, TestGitHash(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", hashType), false, false));
	EXPECT_TRUE(list.empty());

	list.clear();
	EXPECT_EQ(0, m_Git.GetRefsCommitIsOn(list, TestGitHash(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", hashType), true, true));
	ASSERT_EQ(1U, list.size());
	EXPECT_STREQ(L"refs/heads/master", list[0]);

	list.clear();
	EXPECT_EQ(0, m_Git.GetRefsCommitIsOn(list, TestGitHash(L"1fc3c9688e27596d8717b54f2939dc951568f6cb", hashType), true, true));
	ASSERT_EQ(1U, list.size());
	EXPECT_STREQ(L"refs/heads/master", list[0]);

	list.clear();
	EXPECT_EQ(0, m_Git.GetRefsCommitIsOn(list, TestGitHash(L"1fc3c9688e27596d8717b54f2939dc951568f6cb", hashType), false, true));
	ASSERT_EQ(1U, list.size());
	EXPECT_STREQ(L"refs/heads/master", list[0]);

	list.clear();
	EXPECT_EQ(0, m_Git.GetRefsCommitIsOn(list, TestGitHash(L"1fc3c9688e27596d8717b54f2939dc951568f6cb", hashType), true, true, CGit::BRANCH_REMOTE));
	EXPECT_TRUE(list.empty());

	list.clear();
	EXPECT_EQ(0, m_Git.GetRefsCommitIsOn(list, TestGitHash(L"1fc3c9688e27596d8717b54f2939dc951568f6cb", hashType), false, true, CGit::BRANCH_ALL));
	ASSERT_EQ(1U, list.size());
	EXPECT_STREQ(L"refs/heads/master", list[0]);

	list.clear();
	EXPECT_EQ(0, m_Git.GetRefsCommitIsOn(list, TestGitHash(L"1fc3c9688e27596d8717b54f2939dc951568f6cb", hashType), true, false));
	EXPECT_TRUE(list.empty());

	list.clear();
	EXPECT_EQ(0, m_Git.GetRefsCommitIsOn(list, TestGitHash(L"b9ef30183497cdad5c30b88d32dc1bed7951dfeb", hashType), true, false));
	ASSERT_EQ(2U, list.size());
	EXPECT_STREQ(L"refs/tags/also-signed", list[0]);
	EXPECT_STREQ(L"refs/tags/normal-tag", list[1]);

	list.clear();
	EXPECT_EQ(0, m_Git.GetRefsCommitIsOn(list, TestGitHash(L"35c91b4ae2f77f4f21a7aba56d3c473c705d89e6", hashType), true, true));
	ASSERT_EQ(3U, list.size());
	EXPECT_STREQ(L"refs/heads/master", list[0]);
	EXPECT_STREQ(L"refs/heads/master2", list[1]);
	EXPECT_STREQ(L"refs/tags/also-signed", list[2]);

	list.clear();
	EXPECT_EQ(0, m_Git.GetRefsCommitIsOn(list, TestGitHash(L"313a41bc88a527289c87d7531802ab484715974f", hashType), false, true));
	ASSERT_EQ(6U, list.size());
	EXPECT_STREQ(L"refs/heads/forconflict", list[0]);
	EXPECT_STREQ(L"refs/heads/master", list[1]);
	EXPECT_STREQ(L"refs/heads/master2", list[2]);
	EXPECT_STREQ(L"refs/heads/signed-commit", list[3]);
	EXPECT_STREQ(L"refs/heads/simple-conflict", list[4]);
	EXPECT_STREQ(L"refs/heads/subdir/branch", list[5]);

	list.clear();
	EXPECT_EQ(0, m_Git.GetRefsCommitIsOn(list, TestGitHash(L"313a41bc88a527289c87d7531802ab484715974f", hashType), false, true, CGit::BRANCH_REMOTE));
	ASSERT_EQ(2U, list.size());
	EXPECT_STREQ(L"refs/remotes/origin/HEAD", list[0]);
	EXPECT_STREQ(L"refs/remotes/origin/master", list[1]);

	list.clear();
	EXPECT_EQ(0, m_Git.GetRefsCommitIsOn(list, TestGitHash(L"313a41bc88a527289c87d7531802ab484715974f", hashType), false, true, CGit::BRANCH_LOCAL));
	ASSERT_EQ(6U, list.size());
	EXPECT_STREQ(L"refs/heads/forconflict", list[0]);
	EXPECT_STREQ(L"refs/heads/master", list[1]);
	EXPECT_STREQ(L"refs/heads/master2", list[2]);
	EXPECT_STREQ(L"refs/heads/signed-commit", list[3]);
	EXPECT_STREQ(L"refs/heads/simple-conflict", list[4]);
	EXPECT_STREQ(L"refs/heads/subdir/branch", list[5]);

	list.clear();
	EXPECT_EQ(0, m_Git.GetRefsCommitIsOn(list, TestGitHash(L"313a41bc88a527289c87d7531802ab484715974f", hashType), false, true, CGit::BRANCH_ALL));
	ASSERT_EQ(8U, list.size());
	EXPECT_STREQ(L"refs/heads/forconflict", list[0]);
	EXPECT_STREQ(L"refs/remotes/origin/HEAD", list[6]);
	EXPECT_STREQ(L"refs/remotes/origin/master", list[7]);
}

TEST_P(CBasicGitWithTestRepoFixture, GetRefsCommitIsOn)
{
	GetRefsCommitIsOn(m_Git, GIT_HASH_TYPE::GIT_HASH_SHA1);
}

TEST_P(CBasicGitWithTestSHA256RepoFixture, GetRefsCommitIsOn)
{
	GetRefsCommitIsOn(m_Git, GIT_HASH_TYPE::GIT_HASH_SHA256);
}

TEST_P(CBasicGitWithTestRepoFixture, GetUnifiedDiff) // TODO
{
	CString tmpfile = m_Dir.GetTempDir() + L"\\output.txt";
	EXPECT_EQ(0, m_Git.GetUnifiedDiff(CTGitPath(L""), L"b02add66f48814a73aa2f0876d6bbc8662d6a9a8", L"b9ef30183497cdad5c30b88d32dc1bed7951dfeb", tmpfile, false, false, -1, false));
	CString fileContents;
	EXPECT_EQ(true, CStringUtils::ReadStringFromTextFile(tmpfile, fileContents));
	EXPECT_STREQ(L" utf8-nobom.txt | 4 ++--\n 1 file changed, 2 insertions(+), 2 deletions(-)\n\ndiff --git a/utf8-nobom.txt b/utf8-nobom.txt\nindex ffa0d50..c225b3f 100644\n--- a/utf8-nobom.txt\n+++ b/utf8-nobom.txt\n@@ -1,9 +1,9 @@\n-ä#äf34öööäß€9875oe\r\n+ä#äf34ööcöäß€9875oe\r\n fgdjkglsfdg\r\n öäöü45g\r\n fdgi&§$%&hfdsgä\r\n ä#äf34öööäß€9875oe\r\n-öäüpfgmfdg\r\n+öäcüpfgmfdg\r\n €fgfdsg\r\n 45\r\n äü\n\\ No newline at end of file\n", fileContents);
}

static void GetGitNotes(CGit& m_Git, config testConfig) // TODO
{
	if (testConfig != LIBGIT2_ALL)
		return;

	CString notes;
	EXPECT_EQ(0, m_Git.GetGitNotes(CGitHash::FromHexStr(L"1fc3c9688e27596d8717b54f2939dc951568f6cb", GIT_HASH_TYPE::GIT_HASH_SHA1), notes));
	EXPECT_STREQ(L"A note here!\n", notes);

	EXPECT_EQ(0, m_Git.GetGitNotes(CGitHash::FromHexStr(L"1ce788330fd3a306c8ad37654063ceee13a7f172", GIT_HASH_TYPE::GIT_HASH_SHA1), notes));
	EXPECT_STREQ(L"", notes);
}

TEST_P(CBasicGitWithTestRepoFixture, GetGitNotes)
{
	GetGitNotes(m_Git, GetParam());
}

TEST_P(CBasicGitWithTestRepoBareFixture, GetGitNotes)
{
	GetGitNotes(m_Git, GetParam());
}

TEST_P(CBasicGitWithTestRepoFixture, GuessRefForHash) // TODO
{
	CString ref;
	// HEAD
	EXPECT_EQ(0, m_Git.GuessRefForHash(ref, CGitHash::FromHexStr(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", GIT_HASH_TYPE::GIT_HASH_SHA1)));
	EXPECT_STREQ(L"master", ref);

	// local branch
	EXPECT_EQ(0, m_Git.GuessRefForHash(ref, CGitHash::FromHexStr(L"10385764a4d42d7428bbeb245015f8f338fc1e40", GIT_HASH_TYPE::GIT_HASH_SHA1)));
	EXPECT_STREQ(L"forconflict", ref);

	// stash
	EXPECT_EQ(1, m_Git.GuessRefForHash(ref, CGitHash::FromHexStr(L"18da7c332dcad0f37f9977d9176dce0b0c66f3eb", GIT_HASH_TYPE::GIT_HASH_SHA1)));
	EXPECT_STREQ(CString(L"18da7c332dcad0f37f9977d9176dce0b0c66f3eb").Left(m_Git.GetShortHASHLength()), ref);

	// tag only
	EXPECT_EQ(0, m_Git.GuessRefForHash(ref, CGitHash::FromHexStr(L"b9ef30183497cdad5c30b88d32dc1bed7951dfeb", GIT_HASH_TYPE::GIT_HASH_SHA1)));
	EXPECT_STREQ(L"normal-tag", ref);

	// local branch & tag
	EXPECT_EQ(0, m_Git.GuessRefForHash(ref, CGitHash::FromHexStr(L"49ecdfff36bfe2b9b499b33e5034f427e2fa54dd", GIT_HASH_TYPE::GIT_HASH_SHA1)));
	EXPECT_STREQ(L"master2", ref);

	// remote branch
	EXPECT_EQ(0, m_Git.GuessRefForHash(ref, CGitHash::FromHexStr(L"a9d53b535cb49640a6099860ac4999f5a0857b91", GIT_HASH_TYPE::GIT_HASH_SHA1)));
	EXPECT_STREQ(L"origin/HEAD", ref);

	// no ref
	EXPECT_EQ(1, m_Git.GuessRefForHash(ref, CGitHash::FromHexStr(L"1ce788330fd3a306c8ad37654063ceee13a7f172", GIT_HASH_TYPE::GIT_HASH_SHA1)));
	EXPECT_STREQ(CString(L"1ce788330fd3a306c8ad37654063ceee13a7f172").Left(m_Git.GetShortHASHLength()), ref);
}

TEST_P(CBasicGitWithTestRepoFixture, IsResultingCommitBecomeEmpty)
{
	// all files are missing, thus we resulting commit won't be empty
	EXPECT_EQ(FALSE, m_Git.IsResultingCommitBecomeEmpty());
	EXPECT_EQ(FALSE, m_Git.IsResultingCommitBecomeEmpty(true));

	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard master");

	// now we have no staged stuff
	EXPECT_EQ(TRUE, m_Git.IsResultingCommitBecomeEmpty());
	EXPECT_EQ(FALSE, m_Git.IsResultingCommitBecomeEmpty(true));

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe commit --allow-empty -m \"Add test.txt\"");

	// empty commit and no staged files
	EXPECT_EQ(TRUE, m_Git.IsResultingCommitBecomeEmpty());
	EXPECT_EQ(TRUE, m_Git.IsResultingCommitBecomeEmpty(true));

	// create a file and stage it, thus, resulting commits won't be empty
	CString testFile = m_Dir.GetTempDir() + L"\\test.txt";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"this is testing file."));
	EXPECT_EQ(TRUE, m_Git.IsResultingCommitBecomeEmpty());
	EXPECT_EQ(TRUE, m_Git.IsResultingCommitBecomeEmpty(true));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add test.txt");

	EXPECT_EQ(FALSE, m_Git.IsResultingCommitBecomeEmpty());
	EXPECT_EQ(FALSE, m_Git.IsResultingCommitBecomeEmpty(true));
}

TEST(CGit, ParseConflictHashesFromLsFile_Empty)
{
	CGitByteArray byteArray;
	bool baseIsFile = true, localIsFile = true, remoteIsFile = true;
	CGitHash baseHash, localHash, remoteHash;
	EXPECT_NE(0, CGit::ParseConflictHashesFromLsFile(byteArray, GIT_HASH_TYPE::GIT_HASH_SHA1, baseHash, baseIsFile, localHash, localIsFile, remoteHash, remoteIsFile));
}

TEST(CGit, ParseConflictHashesFromLsFile_SimpleConflict) // TODO
{
	constexpr char git_ls_file_u_t_z_output[] = { "M 100644 1f9f46da1ee155aa765d6e379d9d19853358cb07 1	bla.txt\0M 100644 3aa011e7d3609ab9af90c4b10f616312d2be422f 2	bla.txt\0M 100644 56d252d69d535834b9fbfa6f6a633ecd505ea2e6 3	bla.txt" };
	CGitByteArray byteArray;
	byteArray.append(git_ls_file_u_t_z_output, sizeof(git_ls_file_u_t_z_output));
	bool baseIsFile = true, localIsFile = true, remoteIsFile = true;
	CGitHash baseHash, localHash, remoteHash;
	EXPECT_EQ(0, CGit::ParseConflictHashesFromLsFile(byteArray, GIT_HASH_TYPE::GIT_HASH_SHA1, baseHash, baseIsFile, localHash, localIsFile, remoteHash, remoteIsFile));
	EXPECT_STREQ(L"1f9f46da1ee155aa765d6e379d9d19853358cb07", baseHash.ToString());
	EXPECT_TRUE(baseIsFile);
	EXPECT_STREQ(L"3aa011e7d3609ab9af90c4b10f616312d2be422f", localHash.ToString());
	EXPECT_TRUE(localIsFile);
	EXPECT_STREQ(L"56d252d69d535834b9fbfa6f6a633ecd505ea2e6", remoteHash.ToString());
	EXPECT_TRUE(remoteIsFile);
}

TEST(CGit, ParseConflictHashesFromLsFile_SubmoduleConflict_Simple)
{
	constexpr char git_ls_files_u_t_z_output[] = { "M 160000 46a2b8e855d5f6d8b60b81500a9f6779c7f63e63 1	libgit2\0M 160000 533da4ea00703f4ad6d5518e1ce81d20261c40c0 2	libgit2\0M 160000 ab2af775ec467ebb328a7374653f247920f258f3 3	libgit2" };
	CGitByteArray byteArray;
	byteArray.append(git_ls_files_u_t_z_output, sizeof(git_ls_files_u_t_z_output));
	bool baseIsFile = true, localIsFile = true, remoteIsFile = true;
	CGitHash baseHash, localHash, remoteHash;
	EXPECT_EQ(0, CGit::ParseConflictHashesFromLsFile(byteArray, GIT_HASH_TYPE::GIT_HASH_SHA1, baseHash, baseIsFile, localHash, localIsFile, remoteHash, remoteIsFile));
	EXPECT_STREQ(L"46a2b8e855d5f6d8b60b81500a9f6779c7f63e63", baseHash.ToString());
	EXPECT_FALSE(baseIsFile);
	EXPECT_STREQ(L"533da4ea00703f4ad6d5518e1ce81d20261c40c0", localHash.ToString());
	EXPECT_FALSE(localIsFile);
	EXPECT_STREQ(L"ab2af775ec467ebb328a7374653f247920f258f3", remoteHash.ToString());
	EXPECT_FALSE(remoteIsFile);
}

TEST(CGit, ParseConflictHashesFromLsFile_SubmoduleConflict_DeletedModified)
{
	// merged commit where submodule was modified into commit where it was deleted (git status says "deleted by us: libgit2")
	constexpr char git_ls_files_u_t_z_output[] = { "M 160000 46a2b8e855d5f6d8b60b81500a9f6779c7f63e63 1	libgit2\0M 160000 ab2af775ec467ebb328a7374653f247920f258f3 3	libgit2" };
	CGitByteArray byteArray;
	byteArray.append(git_ls_files_u_t_z_output, sizeof(git_ls_files_u_t_z_output));
	bool baseIsFile = true, localIsFile = true, remoteIsFile = true;
	CGitHash baseHash, localHash, remoteHash;
	EXPECT_EQ(0, CGit::ParseConflictHashesFromLsFile(byteArray, GIT_HASH_TYPE::GIT_HASH_SHA1, baseHash, baseIsFile, localHash, localIsFile, remoteHash, remoteIsFile));
	EXPECT_STREQ(L"46a2b8e855d5f6d8b60b81500a9f6779c7f63e63", baseHash.ToString());
	EXPECT_FALSE(baseIsFile);
	EXPECT_STREQ(L"0000000000000000000000000000000000000000", localHash.ToString());
	EXPECT_TRUE(localIsFile);
	EXPECT_STREQ(L"ab2af775ec467ebb328a7374653f247920f258f3", remoteHash.ToString());
	EXPECT_FALSE(remoteIsFile);
}

TEST(CGit, ParseConflictHashesFromLsFile_SubmoduleConflict_ToNormalDir)
{
	// merged commit where libgit2 is a normal folder (git status says "added by us: libgit2" and "new file: libgit2/Neues Textdokument.txt")
	constexpr char git_ls_files_u_t_z_output[] = { "M 160000 533da4ea00703f4ad6d5518e1ce81d20261c40c0 2	libgit2" };
	CGitByteArray byteArray;
	byteArray.append(git_ls_files_u_t_z_output, sizeof(git_ls_files_u_t_z_output));
	bool baseIsFile = true, localIsFile = true, remoteIsFile = true;
	CGitHash baseHash, localHash, remoteHash;
	EXPECT_EQ(0, CGit::ParseConflictHashesFromLsFile(byteArray, GIT_HASH_TYPE::GIT_HASH_SHA1, baseHash, baseIsFile, localHash, localIsFile, remoteHash, remoteIsFile));
	EXPECT_STREQ(L"0000000000000000000000000000000000000000", baseHash.ToString());
	EXPECT_TRUE(baseIsFile);
	EXPECT_STREQ(L"533da4ea00703f4ad6d5518e1ce81d20261c40c0", localHash.ToString());
	EXPECT_FALSE(localIsFile);
	EXPECT_STREQ(L"0000000000000000000000000000000000000000", remoteHash.ToString());
	EXPECT_TRUE(remoteIsFile);
}

TEST(CGit, ParseConflictHashesFromLsFile_SubmoduleConflict_FileSubmodule)
{
	// merged commit where a file with the same name was created (git status says "both added: libgit2")
	constexpr char git_ls_file_u_t_z_output[] = { "M 160000 533da4ea00703f4ad6d5518e1ce81d20261c40c0 2	libgit2\0M 100644 9ae3e601584cc03f8f03f93761416b6599ac7c0d 3	libgit2" };
	CGitByteArray byteArray;
	byteArray.append(git_ls_file_u_t_z_output, sizeof(git_ls_file_u_t_z_output));
	bool baseIsFile = true, localIsFile = true, remoteIsFile = true;
	CGitHash baseHash, localHash, remoteHash;
	EXPECT_EQ(0, CGit::ParseConflictHashesFromLsFile(byteArray, GIT_HASH_TYPE::GIT_HASH_SHA1, baseHash, baseIsFile, localHash, localIsFile, remoteHash, remoteIsFile));
	EXPECT_STREQ(L"0000000000000000000000000000000000000000", baseHash.ToString());
	EXPECT_TRUE(baseIsFile);
	EXPECT_STREQ(L"533da4ea00703f4ad6d5518e1ce81d20261c40c0", localHash.ToString());
	EXPECT_FALSE(localIsFile);
	EXPECT_STREQ(L"9ae3e601584cc03f8f03f93761416b6599ac7c0d", remoteHash.ToString());
	EXPECT_TRUE(remoteIsFile);
}

TEST(CGit, ParseConflictHashesFromLsFile_DeletedFileConflict) // TODO
{
	// file added, modified on branch A, deleted on branch B, merge branch A on B (git status says: "deleted by us")
	constexpr char git_ls_file_u_t_z_output[] = { "M 100644 24091f0add7afc47ac7cdc80ae4d3866b2ef588c 1	Neues Textdokument.txt\0M 100644 293b6f6293106b6ebb5d54ad482d7561b0f1c9ae 3	Neues Textdokument.txt" };
	CGitByteArray byteArray;
	byteArray.append(git_ls_file_u_t_z_output, sizeof(git_ls_file_u_t_z_output));
	bool baseIsFile = true, localIsFile = true, remoteIsFile = true;
	CGitHash baseHash, localHash, remoteHash;
	EXPECT_EQ(0, CGit::ParseConflictHashesFromLsFile(byteArray, GIT_HASH_TYPE::GIT_HASH_SHA1, baseHash, baseIsFile, localHash, localIsFile, remoteHash, remoteIsFile));
	EXPECT_STREQ(L"24091f0add7afc47ac7cdc80ae4d3866b2ef588c", baseHash.ToString());
	EXPECT_TRUE(baseIsFile);
	EXPECT_STREQ(L"0000000000000000000000000000000000000000", localHash.ToString());
	EXPECT_TRUE(localIsFile);
	EXPECT_STREQ(L"293b6f6293106b6ebb5d54ad482d7561b0f1c9ae", remoteHash.ToString());
	EXPECT_TRUE(remoteIsFile);
}

TEST(CGit, ParseConflictHashesFromLsFile_Invalid) // TODO
{
	constexpr char git_ls_file_u_t_z_output[] = { "M 160000 533da4ea00703f4ad6d5518e1ce81d20261c40c0 2	libgit2\0M 100644 9ae3e601584cc03f8f03f93761416b6599ac7c0d 3	libgit2" };
	for (int i = 1; i < sizeof(git_ls_file_u_t_z_output); ++i)
	{
		SCOPED_TRACE("i=" + std::to_string(i));
		if (i == 60)
			continue;
		CGitByteArray byteArray;
		byteArray.append(git_ls_file_u_t_z_output, i);
		bool baseIsFile = true, localIsFile = true, remoteIsFile = true;
		CGitHash baseHash, localHash, remoteHash;
		EXPECT_EQ(-1, CGit::ParseConflictHashesFromLsFile(byteArray, GIT_HASH_TYPE::GIT_HASH_SHA1, baseHash, baseIsFile, localHash, localIsFile, remoteHash, remoteIsFile));
	}
}

TEST(CGit, ParseConflictHashesFromLsFile_SimpleConflict_SHA256)
{
	constexpr char git_ls_file_u_t_z_output[] = { "M 100644 1f9f46da1ee155aa765d6e379d9d19853358cb071f9f46da1ee155aa765d6e37 1	bla.txt\0M 100644 3aa011e7d3609ab9af90c4b10f616312d2be422f3aa011e7d3609ab9af90c4b1 2	bla.txt\0M 100644 56d252d69d535834b9fbfa6f6a633ecd505ea2e656d252d69d535834b9fbfa6f 3	bla.txt" };
	CGitByteArray byteArray;
	byteArray.append(git_ls_file_u_t_z_output, sizeof(git_ls_file_u_t_z_output));
	bool baseIsFile = true, localIsFile = true, remoteIsFile = true;
	CGitHash baseHash{ GIT_HASH_TYPE::GIT_HASH_SHA256 }, localHash{ GIT_HASH_TYPE::GIT_HASH_SHA256 }, remoteHash{ GIT_HASH_TYPE::GIT_HASH_SHA256 };
	EXPECT_EQ(0, CGit::ParseConflictHashesFromLsFile(byteArray, GIT_HASH_TYPE::GIT_HASH_SHA256, baseHash, baseIsFile, localHash, localIsFile, remoteHash, remoteIsFile));
	EXPECT_STREQ(L"1f9f46da1ee155aa765d6e379d9d19853358cb071f9f46da1ee155aa765d6e37", baseHash.ToString());
	EXPECT_TRUE(baseIsFile);
	EXPECT_STREQ(L"3aa011e7d3609ab9af90c4b10f616312d2be422f3aa011e7d3609ab9af90c4b1", localHash.ToString());
	EXPECT_TRUE(localIsFile);
	EXPECT_STREQ(L"56d252d69d535834b9fbfa6f6a633ecd505ea2e656d252d69d535834b9fbfa6f", remoteHash.ToString());
	EXPECT_TRUE(remoteIsFile);
}

TEST(CGit, ParseConflictHashesFromLsFile_DeletedFileConflict_SHA256)
{
	// file added, modified on branch A, deleted on branch B, merge branch A on B (git status says: "deleted by us")
	constexpr char git_ls_file_u_t_z_output[] = { "M 100644 24091f0add7afc47ac7cdc80ae4d3866b2ef588c24091f0add7afc47ac7cdc80 1	Neues Textdokument.txt\0M 100644 293b6f6293106b6ebb5d54ad482d7561b0f1c9ae293b6f6293106b6ebb5d54ad 3	Neues Textdokument.txt" };
	CGitByteArray byteArray;
	byteArray.append(git_ls_file_u_t_z_output, sizeof(git_ls_file_u_t_z_output));
	bool baseIsFile = true, localIsFile = true, remoteIsFile = true;
	CGitHash baseHash{ GIT_HASH_TYPE::GIT_HASH_SHA256 }, localHash{ GIT_HASH_TYPE::GIT_HASH_SHA256 }, remoteHash{ GIT_HASH_TYPE::GIT_HASH_SHA256 };
	EXPECT_EQ(0, CGit::ParseConflictHashesFromLsFile(byteArray, GIT_HASH_TYPE::GIT_HASH_SHA256, baseHash, baseIsFile, localHash, localIsFile, remoteHash, remoteIsFile));
	EXPECT_STREQ(L"24091f0add7afc47ac7cdc80ae4d3866b2ef588c24091f0add7afc47ac7cdc80", baseHash.ToString());
	EXPECT_TRUE(baseIsFile);
	EXPECT_STREQ(GIT_REV_SHA256_ZERO, localHash.ToString());
	EXPECT_TRUE(localIsFile);
	EXPECT_STREQ(L"293b6f6293106b6ebb5d54ad482d7561b0f1c9ae293b6f6293106b6ebb5d54ad", remoteHash.ToString());
	EXPECT_TRUE(remoteIsFile);
}

TEST(CGit, ParseConflictHashesFromLsFile_Invalid_SHA256)
{
	constexpr char git_ls_file_u_t_z_output[] = { "M 160000 533da4ea00703f4ad6d5518e1ce81d20261c40c0533da4ea00703f4ad6d5518e 2	libgit2\0M 100644 9ae3e601584cc03f8f03f93761416b6599ac7c0d9ae3e601584cc03f8f03f937 3	libgit2" };
	for (size_t i = 1; i < sizeof(git_ls_file_u_t_z_output); ++i)
	{
		SCOPED_TRACE("i=" + std::to_string(i));
		if (i == 84) // first line is complete (including its terminating NUL), so this prefix is valid
			continue;
		CGitByteArray byteArray;
		byteArray.append(git_ls_file_u_t_z_output, i);
		bool baseIsFile = true, localIsFile = true, remoteIsFile = true;
		CGitHash baseHash{ GIT_HASH_TYPE::GIT_HASH_SHA256 }, localHash{ GIT_HASH_TYPE::GIT_HASH_SHA256 }, remoteHash{ GIT_HASH_TYPE::GIT_HASH_SHA256 };
		EXPECT_EQ(-1, CGit::ParseConflictHashesFromLsFile(byteArray, GIT_HASH_TYPE::GIT_HASH_SHA256, baseHash, baseIsFile, localHash, localIsFile, remoteHash, remoteIsFile));
	}
}

TEST_P(CBasicGitWithSubmoduleRepositoryFixture, GetSubmoduleHash) // TODO
{
	if (GetParam() == GIT_CLI)
	{
		CGitHash submoduleHash;
		CString error;
		EXPECT_EQ(0, g_Git.GetSubmoduleHash(L"something", CGitHash::FromHexStr(L"900539cd24776a94d1b642358ccfdb9d897c8254", GIT_HASH_TYPE::GIT_HASH_SHA1), submoduleHash, error));
		EXPECT_TRUE(submoduleHash.IsEmpty());
		EXPECT_EQ(0, g_Git.GetSubmoduleHash(L"doesnotexist", CGitHash::FromHexStr(L"900539cd24776a94d1b642358ccfdb9d897c8254", GIT_HASH_TYPE::GIT_HASH_SHA1), submoduleHash, error));
		EXPECT_TRUE(submoduleHash.IsEmpty());
	}
	if (GetParam() != LIBGIT2)
		return;

	{
		CGitHash submoduleHash;
		CString error;
		EXPECT_EQ(0, g_Git.GetSubmoduleHash(L"something", CGitHash::FromHexStr(L"900539cd24776a94d1b642358ccfdb9d897c8254", GIT_HASH_TYPE::GIT_HASH_SHA1), submoduleHash, error));
		EXPECT_STREQ(L"35c91b4ae2f77f4f21a7aba56d3c473c705d89e6", submoduleHash.ToString());
	}

	{
		CGitHash submoduleHash;
		CString error;
		EXPECT_EQ(0, g_Git.GetSubmoduleHash(L"something", CGitHash::FromHexStr(L"c8d17f57c7b511aff4aa2fbfae158902281cad8e", GIT_HASH_TYPE::GIT_HASH_SHA1), submoduleHash, error));
		EXPECT_STREQ(L"8eabf9a475b4a15c0f4d2169e5947534dff38037", submoduleHash.ToString());
	}

	{
		CGitHash submoduleHash;
		CString error;
		EXPECT_EQ(-1, g_Git.GetSubmoduleHash(L"some file.txt", CGitHash::FromHexStr(L"e8199180d4f1eda395cb47c6142f78b2c525bb70", GIT_HASH_TYPE::GIT_HASH_SHA1), submoduleHash, error));
		EXPECT_STREQ(L"No submodule found at \"some file.txt\" in revision e8199180d4f1eda395cb47c6142f78b2c525bb70.", error);
	}

	{
		CGitHash submoduleHash;
		CString error;
		EXPECT_EQ(-1, g_Git.GetSubmoduleHash(L"doesnotexist", CGitHash::FromHexStr(L"b9ad06b41c00bd309f9639f92c96165813c6ebe3", GIT_HASH_TYPE::GIT_HASH_SHA1), submoduleHash, error));
		EXPECT_STRNE(L"", error);
	}
}

TEST(CGit, QuoteParameter)
{
	const auto oldCygwinGit = CGit::ms_bCygwinGit;
	const auto oldMsys2Git = CGit::ms_bMsys2Git;
	SCOPE_EXIT{ CGit::ms_bCygwinGit = oldCygwinGit; CGit::ms_bMsys2Git = oldMsys2Git; };
	CGit::ms_bCygwinGit = CGit::ms_bMsys2Git = false;

	EXPECT_STREQ(L"\"\"", CGit::QuoteParameter(L""));
	EXPECT_STREQ(L"\"/\"", CGit::QuoteParameter(L"/"));
	EXPECT_STREQ(L"\"src/Git.h\"", CGit::QuoteParameter(L"src/Git.h"));
	EXPECT_STREQ(L"\"src/Git/\"", CGit::QuoteParameter(L"src/Git/"));
	EXPECT_STREQ(L"\"src/Gi't/\"", CGit::QuoteParameter(L"src/Gi't/"));
	EXPECT_STREQ(L"\"src/Gi%t/\"", CGit::QuoteParameter(L"src/Gi%t/"));
	EXPECT_STREQ(L"\"src/Git/\"", CGit::QuoteParameter(L"src/Git/"));
	EXPECT_STREQ(L"\"src Git/\"", CGit::QuoteParameter(L"src Git/"));
	EXPECT_STREQ(L"\"HEAD~3\"", CGit::QuoteParameter(L"HEAD~3"));
	EXPECT_STREQ(L"\"^HEAD\"", CGit::QuoteParameter(L"^HEAD"));
	EXPECT_STREQ(L"\"ümlaut\"", CGit::QuoteParameter(L"ümlaut"));
	EXPECT_STREQ(L"\"--safe\"", CGit::QuoteParameter(L"--safe"));

	EXPECT_STREQ(L"\"src/Gi$t/\"", CGit::QuoteParameter(L"src/Gi$t/"));
	EXPECT_STREQ(L"\"src/Gi`pwd`t/\"", CGit::QuoteParameter(L"src/Gi`pwd`t/"));

	EXPECT_STREQ(L"\"/\"", CGit::QuoteParameter(L"\\"));
	EXPECT_STREQ(L"\"src/Git.h\"", CGit::QuoteParameter(L"src\\Git.h"));
	EXPECT_STREQ(L"\"C:/src/Git.h\"", CGit::QuoteParameter(L"C:\\src\\Git.h"));
	EXPECT_STREQ(L"\"C:/\"", CGit::QuoteParameter(L"C:\\"));
	EXPECT_STREQ(L"\"//localhost/some/path\"", CGit::QuoteParameter(L"\\\\localhost\\some\\path"));

	EXPECT_THROW(std::ignore = CGit::QuoteParameter(L"src\"/Git.h"), illegal_git_parameter);
	EXPECT_THROW(std::ignore = CGit::QuoteParameter(L"sr\"c/Git.h"), illegal_git_parameter);
	EXPECT_THROW(std::ignore = CGit::QuoteParameter(L"\"git\""), illegal_git_parameter);
	EXPECT_THROW(std::ignore = CGit::QuoteParameter(L"\""), illegal_git_parameter);
	EXPECT_THROW(std::ignore = CGit::QuoteParameter(L"\\\""), illegal_git_parameter);
	EXPECT_THROW(std::ignore = CGit::QuoteParameter(L"git\""), illegal_git_parameter);
	EXPECT_THROW(std::ignore = CGit::QuoteParameter(L"src/Gi*t/"), illegal_git_parameter);
	EXPECT_THROW(std::ignore = CGit::QuoteParameter(L"src/Gi?t/"), illegal_git_parameter);

	// Relaxed mode (e.g., for config)
	EXPECT_STREQ(L"\"C:\\\\\"", CGit::QuoteParameter(L"C:\\", true));
	EXPECT_STREQ(L"\"Hell*o \\\"Git\\\"\"", CGit::QuoteParameter(L"Hell*o \"Git\"", true));
}

static void QuoteParameter_Msys2Cygwin()
{
	EXPECT_STREQ(L"''", CGit::QuoteParameter(L""));
	EXPECT_STREQ(L"'/'", CGit::QuoteParameter(L"/"));
	EXPECT_STREQ(L"'src/Git.h'", CGit::QuoteParameter(L"src/Git.h"));
	EXPECT_STREQ(L"'src/Git/'", CGit::QuoteParameter(L"src/Git/"));
	EXPECT_STREQ(L"'src/Gi'\\''t/'", CGit::QuoteParameter(L"src/Gi't/"));
	EXPECT_STREQ(L"'src/Gi%t/'", CGit::QuoteParameter(L"src/Gi%t/"));
	EXPECT_STREQ(L"'src/Git/'", CGit::QuoteParameter(L"src/Git/"));
	EXPECT_STREQ(L"'src Git/'", CGit::QuoteParameter(L"src Git/"));
	EXPECT_STREQ(L"'HEAD~3'", CGit::QuoteParameter(L"HEAD~3"));
	EXPECT_STREQ(L"'^HEAD'", CGit::QuoteParameter(L"^HEAD"));
	EXPECT_STREQ(L"'ümlaut'", CGit::QuoteParameter(L"ümlaut"));
	EXPECT_STREQ(L"'--safe'", CGit::QuoteParameter(L"--safe"));

	EXPECT_STREQ(L"'src/Gi$t/'", CGit::QuoteParameter(L"src/Gi$t/"));
	EXPECT_STREQ(L"'src/Gi`pwd`t/'", CGit::QuoteParameter(L"src/Gi`pwd`t/"));

	EXPECT_STREQ(L"'/'", CGit::QuoteParameter(L"\\"));
	EXPECT_STREQ(L"'src/Git.h'", CGit::QuoteParameter(L"src\\Git.h"));
	EXPECT_STREQ(L"'C:/src/Git.h'", CGit::QuoteParameter(L"C:\\src\\Git.h"));
	EXPECT_STREQ(L"'C:/'", CGit::QuoteParameter(L"C:\\"));
	EXPECT_STREQ(L"'//localhost/some/path'", CGit::QuoteParameter(L"\\\\localhost\\some\\path"));

	EXPECT_STREQ(L"'src\"/Git.h'", CGit::QuoteParameter(L"src\"/Git.h"));
	EXPECT_STREQ(L"'sr\"c/Git.h'", CGit::QuoteParameter(L"sr\"c/Git.h"));
	EXPECT_STREQ(L"'\"git\"'", CGit::QuoteParameter(L"\"git\""));
	EXPECT_STREQ(L"'\"'", CGit::QuoteParameter(L"\""));
	EXPECT_STREQ(L"'/\"'", CGit::QuoteParameter(L"\\\""));
	EXPECT_STREQ(L"'git\"'", CGit::QuoteParameter(L"git\""));
	EXPECT_STREQ(L"'src/Gi*t/'", CGit::QuoteParameter(L"src/Gi*t/"));
	EXPECT_STREQ(L"'src/Gi?t/'", CGit::QuoteParameter(L"src/Gi?t/"));

	// Relaxed mode (e.g., for config)
	EXPECT_STREQ(L"'C:\\'", CGit::QuoteParameter(L"C:\\", true));
	EXPECT_STREQ(L"'Hell*o \"Git\"'", CGit::QuoteParameter(L"Hell*o \"Git\"", true));
	EXPECT_STREQ(L"'Hell*o'\\''s \"Git\"'", CGit::QuoteParameter(L"Hell*o's \"Git\"", true));
}

TEST(CGit, QuoteParameter_Msys2)
{
	const auto oldCygwinGit = CGit::ms_bCygwinGit;
	const auto oldMsys2Git = CGit::ms_bMsys2Git;
	SCOPE_EXIT{ CGit::ms_bCygwinGit = oldCygwinGit; CGit::ms_bMsys2Git = oldMsys2Git; };
	CGit::ms_bCygwinGit = CGit::ms_bMsys2Git = false;
	CGit::ms_bMsys2Git = true;

	QuoteParameter_Msys2Cygwin();
}

TEST(CGit, QuoteParameter_Cygwin)
{
	const auto oldCygwinGit = CGit::ms_bCygwinGit;
	const auto oldMsys2Git = CGit::ms_bMsys2Git;
	SCOPE_EXIT{ CGit::ms_bCygwinGit = oldCygwinGit; CGit::ms_bMsys2Git = oldMsys2Git; };
	CGit::ms_bCygwinGit = CGit::ms_bMsys2Git = false;
	CGit::ms_bCygwinGit = true;

	QuoteParameter_Msys2Cygwin();
}

TEST(CGit, VectorToARGV_Empty)
{
	const auto argv = CGit::VectorToARGV({});
	ASSERT_TRUE(argv);
	EXPECT_EQ(1, argv.argc);
	EXPECT_NE(nullptr, argv.argv[0]); // we do not care about the string content
	EXPECT_EQ(nullptr, argv.argv[1]);
}

TEST(CGit, VectorToARGV)
{
	const auto argv = CGit::VectorToARGV({ "log", "--format=%H", "", "ü" });
	ASSERT_TRUE(argv);
	ASSERT_EQ(5, argv.argc);
	EXPECT_NE(nullptr, argv.argv[0]); // we do not care about the string content
	EXPECT_STREQ("log", argv.argv[1]);
	EXPECT_STREQ("--format=%H", argv.argv[2]);
	EXPECT_STREQ("", argv.argv[3]);
	EXPECT_STREQ("ü", argv.argv[4]);
	EXPECT_EQ(nullptr, argv.argv[5]);
}

static CString sCommitCmd{ L"git.exe -c user.name=Dummy -c user.email=dummy@example.com commit -q --allow-empty -m " };

class GetSubmodulePointerFixture : public CBasicGitWithEmptyRepositoryFixture
{
public:
	GetSubmodulePointerFixture() = default;
	GetSubmodulePointerFixture(CString objectFormat) : CBasicGitWithEmptyRepositoryFixture(objectFormat) {};

protected:
	CGit m_subgit;
	CGitHash m_subBaseHash, m_subAHash, m_subBHash;

	void SetUp() override
	{
		ASSERT_NO_FATAL_FAILURE(CBasicGitWithEmptyRepositoryFixture::SetUp());

		CString subDir = m_Dir.GetTempDir() + L"\\sub";
		ASSERT_TRUE(::CreateDirectory(subDir, nullptr));
		m_subgit.m_CurrentDir = subDir;
		m_subgit.m_IsUseGitDLL = false;
		ASSERT_GIT_RUN_OK_EMPTY(m_subgit, L"git.exe init -q -b master  --object-format=" + m_objectformat);
		ASSERT_GIT_RUN_OK_EMPTY(m_subgit, sCommitCmd + L"base");
		ASSERT_EQ(0, m_subgit.GetHash(m_subBaseHash, L"HEAD"));
		ASSERT_GIT_RUN_OK_EMPTY(m_subgit, sCommitCmd + L'a');
		ASSERT_EQ(0, m_subgit.GetHash(m_subAHash, L"HEAD"));
		ASSERT_GIT_RUN_OK_EMPTY(m_subgit, L"git.exe checkout -q -b other " + m_subBaseHash.ToString());
		ASSERT_GIT_RUN_OK_EMPTY(m_subgit, sCommitCmd + L'b');
		ASSERT_EQ(0, m_subgit.GetHash(m_subBHash, L"HEAD"));
		ASSERT_NE(m_subAHash, m_subBHash);
	}

	void SetGitlink(const CGitHash& hash)
	{
		ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe update-index --add --cacheinfo 160000," + hash.ToString() + L",sub");
	}

	void CommitSuper(const CString& subject)
	{
		ASSERT_GIT_RUN_OK_EMPTY(m_Git, sCommitCmd + CGit::QuoteParameter(subject));
	}

	// creates a merge conflict in the superproject for the submodule: master=m_subAHash, other=m_subBHash
	void CreateSubmoduleConflict()
	{
		ASSERT_NO_FATAL_FAILURE(SetGitlink(m_subBaseHash));
		ASSERT_NO_FATAL_FAILURE(CommitSuper(L"base"));
		ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe branch other");
		ASSERT_NO_FATAL_FAILURE(SetGitlink(m_subAHash));
		ASSERT_NO_FATAL_FAILURE(CommitSuper(L"a"));
		ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q other");
		ASSERT_NO_FATAL_FAILURE(SetGitlink(m_subBHash));
		ASSERT_NO_FATAL_FAILURE(CommitSuper(L"b"));
		ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q master");
		EXPECT_GIT_RUN_FAIL(1, m_Git, L"git.exe -c user.name=Dummy -c user.email=dummy@example.com merge other");
	}

	void TestCommittedSubmodule()
	{
		ASSERT_NO_FATAL_FAILURE(SetGitlink(m_subAHash));

		CGit::SubmoduleInfo info;
		// pre-fill to verify that the result is reset
		info.mergeconflictMineHash = m_subBHash;
		info.mineLabel = L"stale";
		EXPECT_EQ(0, m_subgit.GetSubmodulePointer(info));
		EXPECT_EQ(m_subAHash, info.superProjectHash);
		EXPECT_TRUE(info.mergeconflictMineHash.IsEmpty());
		EXPECT_TRUE(info.mergeconflictTheirsHash.IsEmpty());
		EXPECT_TRUE(info.AnyMatches(m_subAHash));
		EXPECT_FALSE(info.AnyMatches(m_subBHash));
	}

	void TestMergeConflict()
	{
		ASSERT_NO_FATAL_FAILURE(CreateSubmoduleConflict());

		CGit::SubmoduleInfo info;
		EXPECT_EQ(0, m_subgit.GetSubmodulePointer(info));
		EXPECT_TRUE(info.superProjectHash.IsEmpty());
		EXPECT_EQ(m_subAHash, info.mergeconflictMineHash);
		EXPECT_EQ(m_subBHash, info.mergeconflictTheirsHash);
		EXPECT_STREQ(L"super-project-head", info.mineLabel);
		EXPECT_STREQ(L"super-project-merge-head", info.theirsLabel);
		EXPECT_TRUE(info.AnyMatches(m_subAHash));
		EXPECT_TRUE(info.AnyMatches(m_subBHash));
		EXPECT_FALSE(info.AnyMatches(m_subBaseHash));
	}
};

class GetSubmodulePointerSHA256Fixture : public GetSubmodulePointerFixture
{
public:
	GetSubmodulePointerSHA256Fixture() : GetSubmodulePointerFixture(L"sha256") {};
};

INSTANTIATE_TEST_SUITE_P(CGit, GetSubmodulePointerFixture, testing::Values(LIBGIT2), GitBackendName);
INSTANTIATE_TEST_SUITE_P(CGit, GetSubmodulePointerSHA256Fixture, testing::Values(LIBGIT2), GitBackendName);


TEST_P(GetSubmodulePointerFixture, CommittedSubmodule)
{
	TestCommittedSubmodule();
}

TEST_P(GetSubmodulePointerSHA256Fixture, CommittedSubmodule)
{
	TestCommittedSubmodule();
}

TEST_P(GetSubmodulePointerFixture, PointerIsFromIndexNotSubmoduleHead)
{
	ASSERT_NO_FATAL_FAILURE(SetGitlink(m_subBaseHash));

	// sub's HEAD is m_subBHash (checked out 'other')
	CGit::SubmoduleInfo info;
	EXPECT_EQ(0, m_subgit.GetSubmodulePointer(info));
	EXPECT_EQ(m_subBaseHash, info.superProjectHash);
}

TEST_P(GetSubmodulePointerFixture, SubmoduleNotInIndex)
{
	CGit::SubmoduleInfo info;
	EXPECT_EQ(-1, m_subgit.GetSubmodulePointer(info));
	EXPECT_TRUE(info.superProjectHash.IsEmpty());
	EXPECT_FALSE(info.AnyMatches(m_subAHash));
}

TEST_P(GetSubmodulePointerFixture, NestedPathInSuperproject)
{
	// a plain (non-repository) subdirectory is not a submodule
	const CString plainDir = m_Dir.GetTempDir() + L"\\plain";
	ASSERT_TRUE(::CreateDirectory(plainDir, nullptr));
	m_Git.m_CurrentDir = plainDir;

	CGit::SubmoduleInfo info;
	EXPECT_EQ(-1, m_Git.GetSubmodulePointer(info));
	EXPECT_TRUE(info.superProjectHash.IsEmpty());
}

TEST_P(GetSubmodulePointerFixture, SuperprojectRootItself)
{
	ASSERT_NO_FATAL_FAILURE(SetGitlink(m_subAHash));

	// the root of the repository itself has no pointer in any index

	CGit::SubmoduleInfo info;
	EXPECT_EQ(-1, m_Git.GetSubmodulePointer(info));
	EXPECT_TRUE(info.superProjectHash.IsEmpty());
}

TEST_P(GetSubmodulePointerFixture, MergeConflict)
{
	TestMergeConflict();
}

TEST_P(GetSubmodulePointerSHA256Fixture, MergeConflict)
{
	TestMergeConflict();
}

TEST_P(GetSubmodulePointerFixture, MergeConflictDuringRebase)
{
	ASSERT_NO_FATAL_FAILURE(CreateSubmoduleConflict());
	ASSERT_TRUE(::CreateDirectory(m_Git.m_CurrentDir + L"\\.git\\tgitrebase.active", nullptr));
	EXPECT_TRUE(CTGitPath(m_Git.m_CurrentDir).IsRebaseActive());

	CGit::SubmoduleInfo info;
	EXPECT_EQ(0, m_subgit.GetSubmodulePointer(info));
	EXPECT_EQ(m_subAHash, info.mergeconflictMineHash);
	EXPECT_EQ(m_subBHash, info.mergeconflictTheirsHash);
	EXPECT_STREQ(L"super-project-rebase-head", info.mineLabel);
	EXPECT_STREQ(L"super-project-head", info.theirsLabel);
}

TEST(CGit, GetSubmodulePointer_NotAWorkingTree)
{
	CAutoTempDir dir;

	CGit git;
	git.m_CurrentDir = dir.GetTempDir();

	CGit::SubmoduleInfo info;
	EXPECT_EQ(-1, git.GetSubmodulePointer(info));
	EXPECT_TRUE(info.superProjectHash.IsEmpty());

	ASSERT_GIT_RUN_OK_EMPTY(git, L"git.exe init -q --bare -b main");
	EXPECT_EQ(-1, git.GetSubmodulePointer(info));
	EXPECT_TRUE(info.superProjectHash.IsEmpty());
}
