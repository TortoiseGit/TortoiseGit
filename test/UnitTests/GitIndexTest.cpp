// TortoiseGit - a Windows shell extension for easy version control

// Copyright (C) 2015-2020, 2023-2026 - TortoiseGit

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
#include "RepositoryFixtures.h"
#include "gitindex.h"
#include "gitdll.h"
#include "PathUtils.h"

extern CGitAdminDirMap g_AdminDirMap; // not optimal yet

class GitIndexCBasicGitFixture : public CBasicGitFixture
{
protected:
	virtual void SetUp()
	{
		ASSERT_NO_FATAL_FAILURE(CBasicGitFixture::SetUp());
		g_AdminDirMap.clear();
	}
};

class GitIndexCBasicGitWithTestRepoFixture : public CBasicGitWithTestRepoFixture
{
protected:
	virtual void SetUp()
	{
		ASSERT_NO_FATAL_FAILURE(CBasicGitWithTestRepoFixture::SetUp());
		g_AdminDirMap.clear();
	}
};

class CBasicGitWithMultiLinkedTestWithSubmoduleRepoFixture : public CBasicGitWithTestRepoCreatorFixture
{
protected:
	virtual void SetUp()
	{
		ASSERT_NO_FATAL_FAILURE(CBasicGitWithTestRepoCreatorFixture::SetUp());

		// ====Main Work Tree Setup====
		SetUpTestRepo(m_MainWorkTreePath);

		m_Git.m_CurrentDir = m_MainWorkTreePath;
		ASSERT_TRUE(::SetCurrentDirectory(m_MainWorkTreePath));

		ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q -f master");

		if (CGit::ms_bCygwinGit || CGit::ms_bMsys2Git)
			return;

		// ====Source of the Sub-Module====
		// Setup the repository in which the submodule will be fetched from
		SetUpTestRepo(m_SubmoduleSource);

		//====Sub-Module Inside of The Main Work Tree (Root Level)====
		ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe -c protocol.file.allow=always submodule -q add \"" + m_SubmoduleSource + L"\" sub1");

		ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe -c user.name=Dummy -c user.email=dummy@example.com commit -a -m\"Add submodule for testing\"");

		// ====Linked Work Tree setup (Absolute Path)====
		// Linked worktree using git worktree with an absolute path
		ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe worktree add -q -b TestBranch \"" + m_LinkedWorkTreePath + L"\"");
	}

	CString m_MainWorkTreePath = m_Dir.GetTempDir() + L"\\MainWorkTree";
	CString m_LinkedWorkTreePath = m_Dir.GetTempDir() + L"\\LinkedWorkTree";
	CString m_SubmoduleSource = m_Dir.GetTempDir() + L"\\SubmoduleSource";
};

INSTANTIATE_TEST_SUITE_P(GitIndex, GitIndexCBasicGitFixture, testing::Values(LIBGIT2), GitBackendName);
INSTANTIATE_TEST_SUITE_P(GitIndex, GitIndexCBasicGitWithTestRepoFixture, testing::Values(LIBGIT2), GitBackendName);
INSTANTIATE_TEST_SUITE_P(GitIndex, CBasicGitWithMultiLinkedTestWithSubmoduleRepoFixture, testing::Values(LIBGIT2), GitBackendName);

TEST_P(GitIndexCBasicGitFixture, EmptyDir)
{
	CGitIndexList indexList;
	EXPECT_EQ(-1, indexList.ReadIndex(m_Dir.GetTempDir()));
	EXPECT_EQ(0U, indexList.size());
	EXPECT_FALSE(indexList.m_bHasConflicts);
}


static void ReadAndCheckIndex(CGitIndexList& indexList, const CString& gitdir, const unsigned int offset = 0)
{
	EXPECT_EQ(0, indexList.ReadIndex(gitdir));
	ASSERT_EQ(14 + offset, indexList.size());

	EXPECT_STREQ(L"ansi.txt", indexList[offset].m_FileName);
	EXPECT_EQ(static_cast<uint32_t>(102), indexList[offset].m_Size);
	EXPECT_EQ(8, indexList[offset].m_Flags);
	EXPECT_EQ(0, indexList[offset].m_FlagsExtended);
	EXPECT_STREQ(L"961bdffbfce1bc617fb594091c3229f1cc674d76", indexList[offset].m_IndexHash.ToString());
	EXPECT_STREQ(L"copy/ansi.txt", indexList[1 + offset].m_FileName);
	EXPECT_EQ(static_cast<uint32_t>(103), indexList[1 + offset].m_Size);
	EXPECT_EQ(13, indexList[1 + offset].m_Flags);
	EXPECT_EQ(0, indexList[1 + offset].m_FlagsExtended);
	EXPECT_STREQ(L"4c44667203f943dc5dbdf3cb526cb7ec24f60c09", indexList[1 + offset].m_IndexHash.ToString());
	EXPECT_STREQ(L"copy/utf16-le-nobom.txt", indexList[5 + offset].m_FileName);
	EXPECT_EQ(static_cast<uint32_t>(218), indexList[5 + offset].m_Size);
	EXPECT_EQ(23, indexList[5 + offset].m_Flags);
	EXPECT_EQ(0, indexList[5 + offset].m_FlagsExtended);
	EXPECT_STREQ(L"fbea9ccd85c33fcdb542d8c73f910ea0e70c3ddc", indexList[5 + offset].m_IndexHash.ToString());
	EXPECT_STREQ(L"utf8-nobom.txt", indexList[13 + offset].m_FileName);
	EXPECT_EQ(static_cast<uint32_t>(139), indexList[13 + offset].m_Size);
	EXPECT_EQ(14, indexList[13 + offset].m_Flags);
	EXPECT_EQ(0, indexList[13 + offset].m_FlagsExtended);
	EXPECT_STREQ(L"c225b3f14869ec8b6da32d52bd15dba0b043031d", indexList[13 + offset].m_IndexHash.ToString());
	EXPECT_FALSE(indexList.m_bHasConflicts);
}

TEST_P(GitIndexCBasicGitWithTestRepoFixture, ReadIndex)
{
	CString testFile = m_Dir.GetTempDir() + L"\\1.txt";
	{
		CGitIndexList indexList;
		ReadAndCheckIndex(indexList, m_Dir.GetTempDir());

		EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"this is testing file."));
		EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add 1.txt");
	}

	{
		CGitIndexList indexList;
		ReadAndCheckIndex(indexList, m_Dir.GetTempDir(), 1);

		EXPECT_STREQ(L"1.txt", indexList[0].m_FileName);
		EXPECT_EQ(static_cast<uint32_t>(21), indexList[0].m_Size);
		EXPECT_EQ(5, indexList[0].m_Flags);
		EXPECT_EQ(0, indexList[0].m_FlagsExtended);
		EXPECT_STREQ(L"e4aac1275dfc440ec521a76e9458476fe07038bb", indexList[0].m_IndexHash.ToString());
		EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe rm -f 1.txt");
	}

	{
		CGitIndexList indexList;
		ReadAndCheckIndex(indexList, m_Dir.GetTempDir());

		EXPECT_TRUE(CStringUtils::WriteStringToTextFile(testFile, L"this is testing file."));
		EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add -N 1.txt");
	}

	{
		CGitIndexList indexList;
		ReadAndCheckIndex(indexList, m_Dir.GetTempDir(), 1);

		EXPECT_STREQ(L"1.txt", indexList[0].m_FileName);
		EXPECT_EQ(static_cast<uint32_t>(0), indexList[0].m_Size);
		EXPECT_EQ(16389, indexList[0].m_Flags);
		EXPECT_EQ(GIT_INDEX_ENTRY_INTENT_TO_ADD, indexList[0].m_FlagsExtended);
		EXPECT_STREQ(L"e69de29bb2d1d6434b8b29ae775ad8c2e48c5391", indexList[0].m_IndexHash.ToString());
	}
}

TEST_P(GitIndexCBasicGitWithTestRepoFixture, GetFileStatus)
{
	CGitIndexList indexList;
	ReadAndCheckIndex(indexList, m_Dir.GetTempDir());

	git_wc_status2_t status = { git_wc_status_none, false, false };
	EXPECT_EQ(0, indexList.GetFileStatus(m_Dir.GetTempDir(), L"does-not-exist.txt", status, 10, 20, false));
	EXPECT_EQ(git_wc_status_unversioned, status.status);

	__int64 time = -1;
	__int64 filesize = -1;
	status = { git_wc_status_none, false, false };
	EXPECT_EQ(-1, CGit::GetFileModifyTime(CombinePath(m_Dir.GetTempDir(), L"ansi.txt"), &time, nullptr, &filesize));
	EXPECT_EQ(0, indexList.GetFileStatus(m_Dir.GetTempDir(), L"ansi.txt", status, time, filesize, false));
	EXPECT_EQ(git_wc_status_deleted, status.status);
	filesize = 42; // some arbitrary size, i.e., file exists but is changed
	EXPECT_EQ(0, indexList.GetFileStatus(m_Dir.GetTempDir(), L"ansi.txt", status, time, filesize, false));
	EXPECT_EQ(git_wc_status_modified, status.status);

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe reset --hard");

	EXPECT_EQ(0, CGit::GetFileModifyTime(CombinePath(m_Dir.GetTempDir(), L"ansi.txt"), &time, nullptr, &filesize));
	status = { git_wc_status_none, false, false };
	EXPECT_EQ(0, indexList.GetFileStatus(m_Dir.GetTempDir(), L"ansi.txt", status, time, filesize, false));
	EXPECT_EQ(git_wc_status_normal, status.status);
	EXPECT_FALSE(status.assumeValid);
	EXPECT_FALSE(status.skipWorktree);

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(CombinePath(m_Dir.GetTempDir(), L"ansi.txt"), L"this is testing file."));
	EXPECT_EQ(0, CGit::GetFileModifyTime(CombinePath(m_Dir.GetTempDir(), L"ansi.txt"), &time, nullptr, &filesize));
	status = { git_wc_status_none, false, false };
	EXPECT_EQ(0, indexList.GetFileStatus(m_Dir.GetTempDir(), L"ansi.txt", status, time, filesize, false));
	EXPECT_EQ(git_wc_status_modified, status.status);
	EXPECT_FALSE(status.assumeValid);
	EXPECT_FALSE(status.skipWorktree);

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(CombinePath(m_Dir.GetTempDir(), L"just-added.txt"), L"this is testing file."));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add -- just-added.txt");

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(CombinePath(m_Dir.GetTempDir(), L"noted-as-added.txt"), L"this is testing file."));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add -N -- noted-as-added.txt");

	CGitIndexList indexList2;
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe update-index --skip-worktree -- ansi.txt");
	EXPECT_EQ(0, indexList2.ReadIndex(m_Dir.GetTempDir()));
	EXPECT_FALSE(indexList2.m_bHasConflicts);
	status = { git_wc_status_none, false, false };
	EXPECT_EQ(0, indexList2.GetFileStatus(m_Dir.GetTempDir(), L"ansi.txt", status, time, filesize, false));
	EXPECT_EQ(git_wc_status_normal, status.status);
	EXPECT_FALSE(status.assumeValid);
	EXPECT_TRUE(status.skipWorktree);

	EXPECT_EQ(0, CGit::GetFileModifyTime(CombinePath(m_Dir.GetTempDir(), L"just-added.txt"), &time, nullptr, &filesize));
	status = { git_wc_status_none, false, false };
	EXPECT_EQ(0, indexList2.GetFileStatus(m_Dir.GetTempDir(), L"just-added.txt", status, time, filesize, false));
	EXPECT_EQ(git_wc_status_normal, status.status);

	EXPECT_EQ(0, CGit::GetFileModifyTime(CombinePath(m_Dir.GetTempDir(), L"noted-as-added.txt"), &time, nullptr, &filesize));
	status = { git_wc_status_none, false, false };
	EXPECT_EQ(0, indexList2.GetFileStatus(m_Dir.GetTempDir(), L"noted-as-added.txt", status, time, filesize, false));
	EXPECT_EQ(git_wc_status_added, status.status);
	EXPECT_FALSE(status.assumeValid);
	EXPECT_FALSE(status.skipWorktree);

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe update-index --no-skip-worktree ansi.txt");

	Sleep(1000);
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(CombinePath(m_Dir.GetTempDir(), L"just-added.txt"), L"this IS testing file."));
	EXPECT_EQ(0, CGit::GetFileModifyTime(CombinePath(m_Dir.GetTempDir(), L"just-added.txt"), &time, nullptr, &filesize));
	status = { git_wc_status_none, false, false };
	EXPECT_EQ(0, indexList2.GetFileStatus(m_Dir.GetTempDir(), L"just-added.txt", status, time, filesize, false));
	EXPECT_EQ(git_wc_status_modified, status.status);

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --force forconflict");

	EXPECT_GIT_RUN_FAIL(1, m_Git, L"git.exe merge simple-conflict");

	CGitIndexList indexList3;
	EXPECT_EQ(0, indexList3.ReadIndex(m_Dir.GetTempDir()));
	EXPECT_EQ(9U, indexList3.size());
	EXPECT_TRUE(indexList3.m_bHasConflicts);

	EXPECT_EQ(0, CGit::GetFileModifyTime(CombinePath(m_Dir.GetTempDir(), L"ansi.txt"), &time, nullptr, &filesize));
	status = { git_wc_status_none, false, false };
	EXPECT_EQ(0, indexList3.GetFileStatus(m_Dir.GetTempDir(), L"ansi.txt", status, time, filesize, false));
	EXPECT_EQ(git_wc_status_conflicted, status.status);
}

static void CheckHeadTreeItem(const CGitHeadFileList& headList, LPCWSTR filename, LPCWSTR hash, const bool ignoreCase = false)
{
	const auto index = SearchInSortVector(headList, filename, -1, ignoreCase);
	ASSERT_NE(NPOS, index);
	EXPECT_STREQ(filename, headList[index].m_FileName);
	EXPECT_STREQ(hash, headList[index].m_Hash.ToString());
}

static void ReadAndCheckHeadTree(CGitHeadFileList& headList, const CString& gitdir, const bool ignoreCase = false, const unsigned int offset = 0)
{
	EXPECT_TRUE(headList.CheckHeadUpdate());
	ASSERT_EQ(0, headList.ReadHeadHashAndTree(gitdir, false));
	EXPECT_FALSE(headList.CheckHeadUpdate());
	ASSERT_EQ(15 + offset, headList.size());

	CheckHeadTreeItem(headList, L"ansi.txt", L"961bdffbfce1bc617fb594091c3229f1cc674d76", ignoreCase);
	CheckHeadTreeItem(headList, L"copy/ansi.txt", L"4c44667203f943dc5dbdf3cb526cb7ec24f60c09", ignoreCase);
	CheckHeadTreeItem(headList, L"copy/utf16-le-nobom.txt", L"fbea9ccd85c33fcdb542d8c73f910ea0e70c3ddc", ignoreCase);
	CheckHeadTreeItem(headList, L"utf8-nobom.txt", L"c225b3f14869ec8b6da32d52bd15dba0b043031d", ignoreCase);
	EXPECT_FALSE(headList.CheckHeadUpdate());
}

TEST_P(GitIndexCBasicGitFixture, ReadHeadHashAndTreeUnborn)
{
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe init -q");

	CGitHeadFileList headList;
	EXPECT_TRUE(headList.CheckHeadUpdate());
	ASSERT_EQ(0, headList.ReadHeadHashAndTree(m_Dir.GetTempDir(), false));
	EXPECT_TRUE(headList.GetHEADHash().IsEmpty());
	EXPECT_TRUE(headList.CheckHeadUpdate());
	EXPECT_TRUE(headList.empty());

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(CombinePath(m_Dir.GetTempDir(), L"1.txt"), L"this is testing file."));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add 1.txt");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe -c user.name=Dummy -c user.email=dummy@example.com commit -m \"Initial commit\"");
	EXPECT_TRUE(headList.CheckHeadUpdate());
	EXPECT_TRUE(headList.empty());

	CGitHeadFileList headList2;
	ASSERT_EQ(0, headList2.ReadHeadHashAndTree(m_Dir.GetTempDir(), false));
	ASSERT_EQ(1U, headList2.size());
	EXPECT_STREQ(L"1.txt", headList2[0].m_FileName);
	EXPECT_STREQ(L"e4aac1275dfc440ec521a76e9458476fe07038bb", headList2[0].m_Hash.ToString());
	EXPECT_FALSE(headList2.CheckHeadUpdate());

	CGitHash head;
	EXPECT_EQ(0, m_Git.GetHash(head, L"HEAD"));
	EXPECT_STREQ(head.ToString(), headList2.GetHEADHash().ToString());
}

TEST_P(GitIndexCBasicGitWithTestRepoFixture, ReadHeadHashAndTree)
{
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q -f master");
	CGitHeadFileList headList;
	ASSERT_NO_FATAL_FAILURE(ReadAndCheckHeadTree(headList, m_Dir.GetTempDir()));
	EXPECT_STREQ(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", headList.GetHEADHash().ToString());

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(CombinePath(m_Dir.GetTempDir(), L"1.txt"), L"this is testing file."));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add 1.txt");
	EXPECT_FALSE(headList.CheckHeadUpdate());

	CGitHeadFileList headList2;
	ASSERT_NO_FATAL_FAILURE(ReadAndCheckHeadTree(headList2, m_Dir.GetTempDir()));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe -c user.name=Dummy -c user.email=dummy@example.com commit -m \"Add testing file\"");
	EXPECT_TRUE(headList.CheckHeadUpdate());
	EXPECT_TRUE(headList2.CheckHeadUpdate());
	EXPECT_EQ(15U, headList.size());

	CGitHash head;
	EXPECT_EQ(0, m_Git.GetHash(head, L"HEAD"));

	CGitHeadFileList headList3;
	ASSERT_NO_FATAL_FAILURE(ReadAndCheckHeadTree(headList3, m_Dir.GetTempDir(), false, 1));
	EXPECT_STREQ(head.ToString(), headList3.GetHEADHash().ToString());
	CheckHeadTreeItem(headList3, L"1.txt", L"e4aac1275dfc440ec521a76e9458476fe07038bb");

	{
		CAutoFile handle = CreateFile(m_Git.m_CurrentDir + L"\\.git\\refs\\heads\\master", GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		ASSERT_TRUE(handle);
		FILETIME ft;
		EXPECT_EQ(TRUE, GetFileTime(handle, nullptr, nullptr, &ft));
		ft.dwLowDateTime -= 1000 * 60 * 1000;
		EXPECT_NE(0, SetFileTime(handle, nullptr, nullptr, &ft));
	}
	EXPECT_TRUE(headList3.CheckHeadUpdate());
}

TEST_P(GitIndexCBasicGitWithTestRepoFixture, ReadHeadHashAndTreeDetached) // TODO
{
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q -f master");
	CGitHeadFileList headList;
	ASSERT_NO_FATAL_FAILURE(ReadAndCheckHeadTree(headList, m_Dir.GetTempDir()));
	EXPECT_STREQ(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", headList.GetHEADHash().ToString());

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --detach HEAD");
	EXPECT_TRUE(headList.CheckHeadUpdate());

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(CombinePath(m_Dir.GetTempDir(), L"1.txt"), L"this is testing file."));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add 1.txt");

	CGitHeadFileList headList2;
	ASSERT_NO_FATAL_FAILURE(ReadAndCheckHeadTree(headList2, m_Dir.GetTempDir()));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe -c user.name=Dummy -c user.email=dummy@example.com commit -m \"Add testing file\"");
	EXPECT_TRUE(headList.CheckHeadUpdate());
	EXPECT_TRUE(headList2.CheckHeadUpdate());
	EXPECT_EQ(15U, headList.size());

	CGitHeadFileList headList3;
	ASSERT_NO_FATAL_FAILURE(ReadAndCheckHeadTree(headList3, m_Dir.GetTempDir(), false, 1));
	CheckHeadTreeItem(headList3, L"1.txt", L"e4aac1275dfc440ec521a76e9458476fe07038bb");

	CGitHash head;
	EXPECT_EQ(0, m_Git.GetHash(head, L"HEAD"));
	EXPECT_STREQ(head.ToString(), headList3.GetHEADHash().ToString());

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q master");
	EXPECT_TRUE(headList.CheckHeadUpdate());
	EXPECT_TRUE(headList2.CheckHeadUpdate());
	EXPECT_TRUE(headList3.CheckHeadUpdate());

	ASSERT_TRUE(CStringUtils::WriteStringToTextFile(m_Git.m_CurrentDir + L"\\.git\\HEAD", L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6 something"));
	CGitHeadFileList headList4;
	ASSERT_NO_FATAL_FAILURE(ReadAndCheckHeadTree(headList4, m_Dir.GetTempDir()));
	EXPECT_STREQ(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", headList4.GetHEADHash().ToString());
}

TEST_P(GitIndexCBasicGitWithTestRepoFixture, ReadHeadHashAndTreePackedRefs)
{
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q -f master");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe update-ref -d refs/heads/tree-ref");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe pack-refs --all --prune");
	ASSERT_FALSE(PathFileExists(g_AdminDirMap.GetAdminDirConcat(m_Dir.GetTempDir(), L"refs\\heads\\master")));

	CGitHeadFileList headList;
	ASSERT_NO_FATAL_FAILURE(ReadAndCheckHeadTree(headList, m_Dir.GetTempDir()));
	EXPECT_STREQ(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", headList.GetHEADHash().ToString());

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe tag head-list-test");
	EXPECT_FALSE(headList.CheckHeadUpdate());
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe pack-refs --all --prune");
	EXPECT_TRUE(headList.CheckHeadUpdate());

	CGitHeadFileList headList2;
	ASSERT_NO_FATAL_FAILURE(ReadAndCheckHeadTree(headList2, m_Dir.GetTempDir()));
	EXPECT_STREQ(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", headList.GetHEADHash().ToString());

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(CombinePath(m_Dir.GetTempDir(), L"1.txt"), L"this is testing file."));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add 1.txt");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe -c user.name=Dummy -c user.email=dummy@example.com commit -m \"Add testing file\"");
	ASSERT_TRUE(PathFileExists(g_AdminDirMap.GetAdminDirConcat(m_Dir.GetTempDir(), L"refs\\heads\\master")));
	EXPECT_TRUE(headList2.CheckHeadUpdate());

	CGitHeadFileList headList3;
	ASSERT_NO_FATAL_FAILURE(ReadAndCheckHeadTree(headList3, m_Dir.GetTempDir(), false, 1));
	CheckHeadTreeItem(headList3, L"1.txt", L"e4aac1275dfc440ec521a76e9458476fe07038bb");
	CGitHash headNewCommit;
	EXPECT_EQ(0, m_Git.GetHash(headNewCommit, L"HEAD"));
	EXPECT_STREQ(headNewCommit.ToString(), headList3.GetHEADHash().ToString());

	{
		CAutoFile handle = CreateFile(m_Git.m_CurrentDir + L"\\.git\\packed-refs", GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		ASSERT_TRUE(handle);
		FILETIME ft;
		EXPECT_EQ(TRUE, GetFileTime(handle, nullptr, nullptr, &ft));
		ft.dwLowDateTime -= 1000 * 60 * 1000;
		EXPECT_NE(0, SetFileTime(handle, nullptr, nullptr, &ft));
	}
	EXPECT_FALSE(headList3.CheckHeadUpdate()) << "Changing packed-refs file causes reload despite ref is in separate file";

	// removing loose ref file, so that packed-refs need to be considered again
	ASSERT_TRUE(::DeleteFile(m_Git.m_CurrentDir + L"\\.git\\refs\\heads\\master"));
	EXPECT_TRUE(headList3.CheckHeadUpdate());

	CGitHeadFileList headList4;
	ASSERT_NO_FATAL_FAILURE(ReadAndCheckHeadTree(headList4, m_Dir.GetTempDir()));
	EXPECT_STREQ(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", headList.GetHEADHash().ToString());

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q -b zzz " + headNewCommit.ToString());
	EXPECT_TRUE(headList4.CheckHeadUpdate());
	CGitHeadFileList headList5;
	ASSERT_NO_FATAL_FAILURE(ReadAndCheckHeadTree(headList5, m_Dir.GetTempDir(), false, 1));
	CheckHeadTreeItem(headList5, L"1.txt", L"e4aac1275dfc440ec521a76e9458476fe07038bb");
	EXPECT_STREQ(headNewCommit.ToString(), headList5.GetHEADHash().ToString());

	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe pack-refs --all --prune");
	EXPECT_TRUE(headList5.CheckHeadUpdate());
	CGitHeadFileList headList6;
	ASSERT_NO_FATAL_FAILURE(ReadAndCheckHeadTree(headList6, m_Dir.GetTempDir(), false, 1));
	EXPECT_STREQ(headNewCommit.ToString(), headList6.GetHEADHash().ToString());
}

TEST_P(GitIndexCBasicGitWithTestRepoFixture, ReadHeadHashAndTreePackedRefsUnbornBranch)
{
	ASSERT_TRUE(::DeleteFile(m_Dir.GetTempDir() + L"\\.git\\index"));
	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q --orphan orphaned-branch");

	CGitHeadFileList headList1;
	EXPECT_TRUE(headList1.CheckHeadUpdate());
	ASSERT_EQ(0, headList1.ReadHeadHashAndTree(m_Dir.GetTempDir(), false));
	EXPECT_TRUE(headList1.CheckHeadUpdate());
	EXPECT_TRUE(headList1.empty());
	EXPECT_TRUE(headList1.GetHEADHash().IsEmpty());
}

TEST_P(GitIndexCBasicGitWithTestRepoFixture, ReadHeadHashAndTreeInvalidRef) // TODO
{
	ASSERT_TRUE(CStringUtils::WriteStringToTextFile(m_Git.m_CurrentDir + L"\\.git\\HEAD", L"ref: refs/remotes/origin/master"));
	CGitHeadFileList headList;
	EXPECT_TRUE(headList.CheckHeadUpdate());
	ASSERT_EQ(-1, headList.ReadHeadHashAndTree(m_Dir.GetTempDir(), false));
	EXPECT_TRUE(headList.CheckHeadUpdate());
	EXPECT_TRUE(headList.GetHEADHash().IsEmpty());

	ASSERT_TRUE(CStringUtils::WriteStringToTextFile(m_Git.m_CurrentDir + L"\\.git\\HEAD", L"0000100000000000000000000000000000000000a"));
	CGitHeadFileList headList1;
	EXPECT_TRUE(headList1.CheckHeadUpdate());
	ASSERT_EQ(-1, headList1.ReadHeadHashAndTree(m_Dir.GetTempDir(), false));
	EXPECT_TRUE(headList1.CheckHeadUpdate());
	EXPECT_TRUE(headList1.GetHEADHash().IsEmpty());

	ASSERT_TRUE(CStringUtils::WriteStringToTextFile(m_Git.m_CurrentDir + L"\\.git\\refs\\heads\\.invalid", L"0000100000000000000000000000000000000000"));
	ASSERT_TRUE(CStringUtils::WriteStringToTextFile(m_Git.m_CurrentDir + L"\\.git\\HEAD", L"ref: refs/heads/.invalid"));

	CGitHeadFileList headList2;
	EXPECT_TRUE(headList2.CheckHeadUpdate());
	ASSERT_EQ(-1, headList2.ReadHeadHashAndTree(m_Dir.GetTempDir(), false));
	EXPECT_TRUE(headList2.CheckHeadUpdate());
	EXPECT_TRUE(headList2.GetHEADHash().IsEmpty());
}

TEST_P(GitIndexCBasicGitFixture, ReadHeadHashAndTreeIgnoreCase)
{
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe init -q");
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(CombinePath(m_Dir.GetTempDir(), L"One.txt"), L"this is testing file."));
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(CombinePath(m_Dir.GetTempDir(), L"a.txt"), L"this is testing file."));
	EXPECT_TRUE(::CreateDirectory(CombinePath(m_Dir.GetTempDir(), L"Sub"), nullptr));
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(CombinePath(m_Dir.GetTempDir(), L"Sub\\file.txt"), L"this is testing file."));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add -- One.txt a.txt Sub/file.txt");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe -c user.name=Dummy -c user.email=dummy@example.com commit -m \"Add mixed case paths\"");

	CGitHeadFileList headList;
	ASSERT_EQ(0, headList.ReadHeadHashAndTree(m_Dir.GetTempDir(), false));
	ASSERT_EQ(3U, headList.size());
	EXPECT_STREQ(L"One.txt", headList[0].m_FileName);
	EXPECT_STREQ(L"Sub/file.txt", headList[1].m_FileName);
	EXPECT_STREQ(L"a.txt", headList[2].m_FileName);
	EXPECT_EQ(NPOS, SearchInSortVector(headList, L"sub/file.txt", -1, false));
	EXPECT_EQ(1U, SearchInSortVector(headList, L"Sub/file.txt", -1, false));

	CGitHeadFileList headList2;
	ASSERT_EQ(0, headList2.ReadHeadHashAndTree(m_Dir.GetTempDir(), true));
	ASSERT_EQ(3U, headList2.size());
	EXPECT_STREQ(L"a.txt", headList2[0].m_FileName);
	EXPECT_STREQ(L"One.txt", headList2[1].m_FileName);
	EXPECT_STREQ(L"Sub/file.txt", headList2[2].m_FileName);
	EXPECT_EQ(2U, SearchInSortVector(headList2, L"sub/file.txt", -1, true));
	EXPECT_STREQ(L"e4aac1275dfc440ec521a76e9458476fe07038bb", headList2[2].m_Hash.ToString());
}

TEST_P(CBasicGitWithMultiLinkedTestWithSubmoduleRepoFixture, ReadHeadHashAndTreeSubmoduleAndWorktree)
{
	if (CGit::ms_bCygwinGit || CGit::ms_bMsys2Git)
		return;

	CGitHash mainworktreeHeadNewCommit;
	EXPECT_EQ(0, m_Git.GetHash(mainworktreeHeadNewCommit, L"HEAD"));

	CGitHeadFileList headList;
	ASSERT_EQ(0, headList.ReadHeadHashAndTree(m_MainWorkTreePath, false));
	EXPECT_STREQ(mainworktreeHeadNewCommit.ToString(), headList.GetHEADHash().ToString());
	EXPECT_FALSE(headList.CheckHeadUpdate());
	const auto submodule = SearchInSortVector(headList, L"sub1/", -1, false);
	ASSERT_NE(NPOS, submodule);
	EXPECT_EQ(NPOS, SearchInSortVector(headList, L"sub1/ansi.txt", -1, false));
	EXPECT_EQ(NPOS, SearchInSortVector(headList, L"sub1", -1, false));
	EXPECT_STREQ(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", headList[submodule].m_Hash.ToString());

	CGitHeadFileList linkedHeadList;
	ASSERT_EQ(0, linkedHeadList.ReadHeadHashAndTree(m_LinkedWorkTreePath, false));
	EXPECT_STREQ(mainworktreeHeadNewCommit.ToString(), linkedHeadList.GetHEADHash().ToString());
	ASSERT_EQ(headList.size(), linkedHeadList.size());
	for (size_t i = 0; i < headList.size(); ++i)
	{
		EXPECT_STREQ(headList[i].m_FileName, linkedHeadList[i].m_FileName);
		EXPECT_STREQ(headList[i].m_Hash.ToString(), linkedHeadList[i].m_Hash.ToString());
	}
	EXPECT_FALSE(linkedHeadList.CheckHeadUpdate());

	m_Git.m_CurrentDir = m_LinkedWorkTreePath;
	EXPECT_NE(0, SetCurrentDirectory(m_LinkedWorkTreePath));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe checkout -q master2");
	EXPECT_TRUE(linkedHeadList.CheckHeadUpdate());
	EXPECT_FALSE(headList.CheckHeadUpdate());

	CGitHeadFileList linkedHeadList2;
	ASSERT_EQ(0, linkedHeadList2.ReadHeadHashAndTree(m_LinkedWorkTreePath, false));
	EXPECT_STREQ(L"49ecdfff36bfe2b9b499b33e5034f427e2fa54dd", linkedHeadList2.GetHEADHash().ToString());
}

TEST_P(GitIndexCBasicGitFixture, ReadHeadHashAndTree_SHA256) // TODO
{
	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe init -b main --object-format=sha256");

	CGitHeadFileList headList;
	EXPECT_TRUE(headList.CheckHeadUpdate());
	ASSERT_EQ(0, headList.ReadHeadHashAndTree(m_Dir.GetTempDir(), false));
}

TEST_P(GitIndexCBasicGitFixture, ReadHeadHashAndTree_Reftable_Unborn)
{
	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe init -b main --ref-format=reftable");

	CGitHeadFileList headList;
	EXPECT_TRUE(headList.CheckHeadUpdate());
	ASSERT_EQ(0, headList.ReadHeadHashAndTree(m_Dir.GetTempDir(), false));
	EXPECT_TRUE(headList.GetHEADHash().IsEmpty());
	EXPECT_FALSE(headList.CheckHeadUpdate());
	EXPECT_TRUE(headList.empty());

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(CombinePath(m_Dir.GetTempDir(), L"1.txt"), L"this is testing file."));
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add 1.txt");
	EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe -c user.name=Dummy -c user.email=dummy@example.com commit -m \"Initial commit\"");
	EXPECT_TRUE(headList.CheckHeadUpdate());
	EXPECT_TRUE(headList.empty());

	CGitHeadFileList headList2;
	ASSERT_EQ(0, headList2.ReadHeadHashAndTree(m_Dir.GetTempDir(), false));
	ASSERT_EQ(1U, headList2.size());
	EXPECT_STREQ(L"1.txt", headList2[0].m_FileName);
	EXPECT_STREQ(L"e4aac1275dfc440ec521a76e9458476fe07038bb", headList2[0].m_Hash.ToString());
	EXPECT_FALSE(headList2.CheckHeadUpdate());

	CGitHash head;
	EXPECT_EQ(0, m_Git.GetHash(head, L"HEAD"));
	EXPECT_STREQ(head.ToString(), headList2.GetHEADHash().ToString());
}

TEST(GitIndex, SearchInSortVector)
{
	std::vector<CGitFileName> vector;
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"something", 9, false));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"something", 0, false));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"something", -1, false));

	vector.push_back(CGitFileName(L"One", 0, 0));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"something", 9, false));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"something", -1, false));
	EXPECT_EQ(0U, SearchInSortVector(vector, L"something", 0, false)); // do we really need this behavior?
	EXPECT_EQ(0U, SearchInSortVector(vector, L"One", 3, false));
	EXPECT_EQ(0U, SearchInSortVector(vector, L"One", -1, false));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"One/", 4, false));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"one", 3, false));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"one", -1, false));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"one/", 4, false));

	vector.push_back(CGitFileName(L"tWo", 0, 0));
	DoSortFilenametSortVector(vector, false);
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"something", 9, false));
	EXPECT_EQ(0U, SearchInSortVector(vector, L"One", 3, false));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"one", 3, false));
	EXPECT_EQ(1U, SearchInSortVector(vector, L"tWo", 3, false));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"two", 3, false));
	EXPECT_EQ(1U, SearchInSortVector(vector, L"t", 1, false));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"0", 1, false));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"z", 1, false));

	vector.push_back(CGitFileName(L"b/1", 0, 0));
	vector.push_back(CGitFileName(L"b/2", 0, 0));
	vector.push_back(CGitFileName(L"a", 0, 0));
	vector.push_back(CGitFileName(L"b/3", 0, 0));
	vector.push_back(CGitFileName(L"b/4", 0, 0));
	vector.push_back(CGitFileName(L"b/5", 0, 0));
	DoSortFilenametSortVector(vector, false);
	EXPECT_EQ(0U, SearchInSortVector(vector, L"One", 3, false));
	EXPECT_EQ(3U, SearchInSortVector(vector, L"b/2", 3, false));
	EXPECT_EQ(3U, SearchInSortVector(vector, L"b/2", -1, false));
	EXPECT_LT(2U, SearchInSortVector(vector, L"b/", 2, false));
	EXPECT_GE(6U, SearchInSortVector(vector, L"b/", 2, false));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"b/6", 3, false));
	EXPECT_EQ(1U, SearchInSortVector(vector, L"a", 1, false));
	EXPECT_EQ(7U, SearchInSortVector(vector, L"tWo", 3, false));
}

TEST(GitIndex, SearchInSortVector_IgnoreCase)
{
	std::vector<CGitFileName> vector;
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"something", 9, true));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"something", 0, true));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"something", -1, true));

	vector.push_back(CGitFileName(L"One", 0, 0));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"something", 9, true));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"something", -1, true));
	EXPECT_EQ(0U, SearchInSortVector(vector, L"something", 0, true)); // do we really need this behavior?
	EXPECT_EQ(0U, SearchInSortVector(vector, L"One", 3, true));
	EXPECT_EQ(0U, SearchInSortVector(vector, L"One", -1, true));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"One/", 4, true));
	EXPECT_EQ(0U, SearchInSortVector(vector, L"one", 3, true));
	EXPECT_EQ(0U, SearchInSortVector(vector, L"one", -1, true));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"one/", 4, true));

	vector.push_back(CGitFileName(L"tWo", 0, 0));
	DoSortFilenametSortVector(vector, true);
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"something", 9, true));
	EXPECT_EQ(0U, SearchInSortVector(vector, L"One", 3, true));
	EXPECT_EQ(0U, SearchInSortVector(vector, L"one", 3, true));
	EXPECT_EQ(1U, SearchInSortVector(vector, L"tWo", 3, true));
	EXPECT_EQ(1U, SearchInSortVector(vector, L"two", 3, true));
	EXPECT_EQ(1U, SearchInSortVector(vector, L"t", 1, true));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"0", 1, true));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"z", 1, true));

	vector.push_back(CGitFileName(L"b/1", 0, 0));
	vector.push_back(CGitFileName(L"b/2", 0, 0));
	vector.push_back(CGitFileName(L"a", 0, 0));
	vector.push_back(CGitFileName(L"b/3", 0, 0));
	vector.push_back(CGitFileName(L"b/4", 0, 0));
	vector.push_back(CGitFileName(L"b/5", 0, 0));
	DoSortFilenametSortVector(vector, true);
	EXPECT_EQ(0U, SearchInSortVector(vector, L"a", 1, true));
	EXPECT_EQ(2U, SearchInSortVector(vector, L"b/2", 3, true));
	EXPECT_EQ(2U, SearchInSortVector(vector, L"b/2", -1, true));
	EXPECT_LT(1U, SearchInSortVector(vector, L"b/", 2, true));
	EXPECT_GE(5U, SearchInSortVector(vector, L"b/", 2, true));
	EXPECT_EQ(NPOS, SearchInSortVector(vector, L"b/6", 3, true));
	EXPECT_EQ(6U, SearchInSortVector(vector, L"One", 3, true));
	EXPECT_EQ(7U, SearchInSortVector(vector, L"tWo", 3, true));
}

static void CheckRangeInSortVector(const bool ignoreCase)
{
	std::vector<CGitFileName> vector;

	size_t start = NPOS;
	size_t end = NPOS;
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"something", 9, ignoreCase, &start, &end, NPOS));
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"something", 9, ignoreCase, &start, &end, 0));
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"something", 9, ignoreCase, &start, nullptr, 0));
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"something", 9, ignoreCase, nullptr, &end, 0));
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"something", 9, ignoreCase, nullptr, &end, 1));
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"", 0, ignoreCase, &start, &end, 0));
	EXPECT_EQ(NPOS, start);
	EXPECT_EQ(NPOS, end);

	vector.push_back(CGitFileName(L"a", 0, 0));
	start = end = NPOS;
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"something", 9, ignoreCase, &start, &end, NPOS));
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"something", 9, ignoreCase, &start, nullptr, 0));
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"something", 9, ignoreCase, nullptr, &end, 0));
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"something", 9, ignoreCase, nullptr, &end, 1));

	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"a", 1, ignoreCase, &start, &end, NPOS));
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"a", 1, ignoreCase, &start, nullptr, 0));
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"a", 1, ignoreCase, nullptr, &end, 0));
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"a", 1, ignoreCase, nullptr, &end, 1));
	start = end = NPOS;
	EXPECT_EQ(0, GetRangeInSortVector(vector, L"", 0, ignoreCase, &start, &end, 0));
	EXPECT_EQ(0U, start);
	EXPECT_EQ(0U, end);
	start = end = NPOS;
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"", 0, ignoreCase, &start, &end, 1));

	start = end = NPOS;
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"0", 1, ignoreCase, &start, &end, 0));
	EXPECT_EQ(NPOS, start);
	EXPECT_EQ(NPOS, end);
	start = end = NPOS;
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"b", 1, ignoreCase, &start, &end, 0));
	EXPECT_EQ(NPOS, start);
	EXPECT_EQ(NPOS, end);

	start = end = NPOS;
	EXPECT_EQ(0, GetRangeInSortVector(vector, L"a", 1, ignoreCase, &start, &end, 0));
	EXPECT_EQ(0U, start);
	EXPECT_EQ(0U, end);

	vector.push_back(CGitFileName(L"b/1", 0, 0));
	vector.push_back(CGitFileName(L"b/2", 0, 0));
	vector.push_back(CGitFileName(L"b/3", 0, 0));
	vector.push_back(CGitFileName(L"b/4", 0, 0));
	vector.push_back(CGitFileName(L"b/5", 0, 0));

	start = end = NPOS;
	EXPECT_EQ(0, GetRangeInSortVector(vector, L"a", 1, ignoreCase, &start, &end, 0));
	EXPECT_EQ(0U, start);
	EXPECT_EQ(0U, end);

	start = end = NPOS;
	EXPECT_EQ(0, GetRangeInSortVector(vector, L"b/", 2, ignoreCase, &start, &end, 1));
	EXPECT_EQ(1U, start);
	EXPECT_EQ(5U, end);

	start = end = NPOS;
	EXPECT_EQ(0, GetRangeInSortVector(vector, L"b/", 2, ignoreCase, &start, &end, 2));
	EXPECT_EQ(1U, start);
	EXPECT_EQ(5U, end);

	start = end = NPOS;
	EXPECT_EQ(0, GetRangeInSortVector(vector, L"b/", 2, ignoreCase, &start, &end, 4));
	EXPECT_EQ(1U, start);
	EXPECT_EQ(5U, end);

	start = end = NPOS;
	EXPECT_EQ(0, GetRangeInSortVector(vector, L"b/", 2, ignoreCase, &start, &end, 5));
	EXPECT_EQ(1U, start);
	EXPECT_EQ(5U, end);

	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"b/", 2, ignoreCase, &start, &end, 6)); // 6 is >= vector.size()

	start = end = NPOS;
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"c/", 2, ignoreCase, &start, &end, 0));
	EXPECT_EQ(NPOS, start);
	EXPECT_EQ(NPOS, end);

	start = end = NPOS;
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"c/", 2, ignoreCase, &start, &end, 5));
	EXPECT_EQ(NPOS, start);
	EXPECT_EQ(NPOS, end);

	vector.push_back(CGitFileName(L"c", 0, 0));
	vector.push_back(CGitFileName(L"d", 0, 0));

	start = end = NPOS;
	EXPECT_EQ(0, GetRangeInSortVector(vector, L"b/", 2, ignoreCase, &start, &end, 1));
	EXPECT_EQ(1U, start);
	EXPECT_EQ(5U, end);

	start = end = NPOS;
	EXPECT_EQ(0, GetRangeInSortVector(vector, L"b/", 2, ignoreCase, &start, &end, 2));
	EXPECT_EQ(1U, start);
	EXPECT_EQ(5U, end);

	start = end = NPOS;
	EXPECT_EQ(0, GetRangeInSortVector(vector, L"b/", 2, ignoreCase, &start, &end, 4));
	EXPECT_EQ(1U, start);
	EXPECT_EQ(5U, end);

	start = end = NPOS;
	EXPECT_EQ(0, GetRangeInSortVector(vector, L"b/", 2, ignoreCase, &start, &end, 5));
	EXPECT_EQ(1U, start);
	EXPECT_EQ(5U, end);

	start = end = NPOS;
	EXPECT_EQ(-1, GetRangeInSortVector(vector, L"c/", 2, ignoreCase, &start, &end, 6));
	EXPECT_EQ(NPOS, start);
	EXPECT_EQ(NPOS, end);

	start = end = NPOS;
	EXPECT_EQ(0, GetRangeInSortVector(vector, L"c", 1, ignoreCase, &start, &end, 6));
	EXPECT_EQ(6U, start);
	EXPECT_EQ(6U, end);

	start = end = NPOS;
	EXPECT_EQ(0, GetRangeInSortVector(vector, L"", 0, ignoreCase, &start, &end, 0));
	EXPECT_EQ(0U, start);
	EXPECT_EQ(7U, end);
}

TEST(GitIndex, GetRangeInSortVector)
{
	CheckRangeInSortVector(false);
	CheckRangeInSortVector(true);
}

TEST(GitIndex, CGitIgnoreItem)
{
	CAutoTempDir tempDir;
	CGitIgnoreItem ignoreItem;

	int ignoreCase = 0;
	int type = DT_DIR;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/not-ignored", type));
	type = DT_REG;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/not-ignored", type));

	EXPECT_EQ(-1, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), L"does-not-exist", false, &ignoreCase));
	EXPECT_EQ(-1, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), L"does-not-exist", true, &ignoreCase));

	CString ignoreFile = tempDir.GetTempDir() + L"\\.gitignore";

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(ignoreFile, L""));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, false, &ignoreCase));
	EXPECT_STREQ("", ignoreItem.m_BaseDir);
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, true, &ignoreCase));
	EXPECT_STREQ("", ignoreItem.m_BaseDir);

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(ignoreFile, L"#"));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, false, &ignoreCase));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, true, &ignoreCase));

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(ignoreFile, L"# comment"));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, false, &ignoreCase));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, true, &ignoreCase));

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(ignoreFile, L"\n"));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, false, &ignoreCase));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, true, &ignoreCase));

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(ignoreFile, L"\n#"));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, false, &ignoreCase));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, true, &ignoreCase));

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(ignoreFile, L"*.tmp\n"));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, false, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("text.tmp", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/text.tmp", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("1.tmp.1", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("text.tMp", type));
	ignoreCase = 1;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("text.tmp", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/text.tmp", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("1.tmp.1", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("text.tMp", type));
	type = DT_REG;
	ignoreCase = 0;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("text.tmp", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/text.tmp", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("1.tmp.1", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("text.tMp", type));
	ignoreCase = 1;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("text.tmp", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/text.tmp", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("1.tmp.1", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("text.tMp", type));
	ignoreCase = 0;
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, true, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("text.tmp", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/text.tmp", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("1.tmp.1", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("text.tMp", type));
	type = DT_REG;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("text.tmp", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/text.tmp", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("1.tmp.1", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("text.tMp", type));

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(ignoreFile, L"*.tMp\n"));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, false, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("text.tMp", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/text.tMp", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("1.tMp.1", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("text.tmp", type));
	ignoreCase = 1;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("text.tMp", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/text.tMp", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("1.tmp.1", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("text.tmp", type));
	type = DT_REG;
	ignoreCase = 0;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("text.tMp", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/text.tMp", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("1.tMp.1", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("text.tmp", type));
	ignoreCase = 1;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("text.tMp", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/text.tMp", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("1.tMp.1", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("text.tmp", type));
	ignoreCase = 0;
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, true, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("text.tMp", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/text.tMp", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("1.tMp.1", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("text.tmp", type));
	type = DT_REG;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("text.tMp", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/text.tMp", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("1.tMp.1", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("text.tmp", type));

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(ignoreFile, L"some-file\n"));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, false, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subDir/some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/some-File", type));
	ignoreCase = 1;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subDir/some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-File", type));
	type = DT_REG;
	ignoreCase = 0;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subDir/some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/some-File", type));
	ignoreCase = 1;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subDir/some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-File", type));
	ignoreCase = 0;
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, true, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subDir/some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/some-File", type));
	ignoreCase = 1;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subDir/some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-File", type));
	ignoreCase = 0;
	type = DT_REG;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subDir/some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/some-File", type));
	ignoreCase = 1;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subDir/some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-File", type));

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(ignoreFile, L"some-File\n"));
	ignoreCase = 0;
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, false, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-File", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-File", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subDir/some-File", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	ignoreCase = 1;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-File", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subDir/some-File", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	type = DT_REG;
	ignoreCase = 0;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-File", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-File", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subDir/some-File", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	ignoreCase = 1;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("not-ignored", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/not-ignored", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-File", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-File", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subDir/some-File", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-file", type));

	ignoreCase = 1;
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(ignoreFile, L"\n\nsome-file\n"));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, false, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	type = DT_REG;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, true, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	type = DT_REG;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-file", type));

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(ignoreFile, L"/some-file"));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, false, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	type = DT_REG;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, true, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/some-file", type));
	type = DT_REG;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/some-file", type));

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(ignoreFile, L"some-dir/"));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, false, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-dir", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("some-dir/some-file", type));
	type = DT_REG;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("some-dir", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("some-dir/some-file", type));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, true, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-dir", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("some-dir/some-file", type));
	type = DT_REG;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("some-dir", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("some-dir/some-file", type));

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(ignoreFile, L"some-*\n!some-file"));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, false, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-dir", type));
	EXPECT_EQ(0, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("something", type));
	type = DT_REG;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-dir", type));
	EXPECT_EQ(0, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("something", type));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, true, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-dir", type));
	EXPECT_EQ(0, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("something", type));
	type = DT_REG;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-dir", type));
	EXPECT_EQ(0, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("something", type));

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(ignoreFile, L"some-file\nanother/dir/*"));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, false, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("some-dir", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("another", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("another/dir", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("another/dir/some", type));
	type = DT_REG;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("some-dir", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("another", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("another/dir", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("another/dir/some", type));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, true, &ignoreCase));
	type = DT_DIR;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("some-dir", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("another", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("another/dir", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("another/dir/some", type));
	type = DT_REG;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("some-dir", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-file", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("another", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("another/dir", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("another/dir/some", type));

	EXPECT_TRUE(::CreateDirectory(tempDir.GetTempDir() + L"\\subdir", nullptr));
	ignoreFile = tempDir.GetTempDir() + L"\\subdir\\.gitignore";
	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(ignoreFile, L"/something"));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, false, &ignoreCase));
	EXPECT_STREQ("subdir/", ignoreItem.m_BaseDir);
	type = DT_DIR;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("something/more", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("some-dir/something", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/something/more", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/some-dir/something", type));
	type = DT_REG;
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("something/more", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("some-dir/something", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/something/more", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/some-dir/something", type));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, true, &ignoreCase));
	EXPECT_STREQ("", ignoreItem.m_BaseDir);
	type = DT_DIR;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("something/more", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("some-dir/something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/something/more", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/some-dir/something", type));
	type = DT_REG;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("something/more", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("some-dir/something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/something/more", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/some-dir/something", type));

	EXPECT_TRUE(CStringUtils::WriteStringToTextFile(ignoreFile, L"something"));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, false, &ignoreCase));
	EXPECT_STREQ("subdir/", ignoreItem.m_BaseDir);
	type = DT_DIR;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("something/more", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-dir/something", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/something/more", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-dir/something", type));
	type = DT_REG;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("something/more", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-dir/something", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/something/more", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-dir/something", type));
	EXPECT_EQ(0, ignoreItem.FetchIgnoreList(tempDir.GetTempDir(), ignoreFile, true, &ignoreCase));
	EXPECT_STREQ("", ignoreItem.m_BaseDir);
	type = DT_DIR;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("something/more", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-dir/something", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/something/more", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-dir/something", type));
	type = DT_REG;
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("something/more", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("some-dir/something", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/something", type));
	EXPECT_EQ(-1, ignoreItem.IsPathIgnored("subdir/something/more", type));
	EXPECT_EQ(1, ignoreItem.IsPathIgnored("subdir/some-dir/something", type));
}

TEST_P(CBasicGitWithMultiLinkedTestWithSubmoduleRepoFixture, AdminDirMap) // Submodule & Test
{
	CString adminDir;
	CString workDir;

	// Test if the main work tree admin directory can be found
	adminDir = g_AdminDirMap.GetAdminDir(m_MainWorkTreePath);
	EXPECT_TRUE(CPathUtils::IsSamePath(CPathUtils::BuildPathWithPathDelimiter(m_MainWorkTreePath) + L".git", adminDir));

	// Test test main work tree reverse lookup
	workDir = g_AdminDirMap.GetWorkingCopy(CPathUtils::BuildPathWithPathDelimiter(m_MainWorkTreePath) + L".git");
	EXPECT_TRUE(CPathUtils::IsSamePath(m_MainWorkTreePath, workDir));

	if (CGit::ms_bCygwinGit || CGit::ms_bMsys2Git)
		return;

	// Test if the linked repository admin directory can be found (**WITHOUT** trailing path delimiter)
	adminDir = g_AdminDirMap.GetAdminDir(m_LinkedWorkTreePath);
	EXPECT_TRUE(CPathUtils::IsSamePath(CPathUtils::BuildPathWithPathDelimiter(m_MainWorkTreePath) + L".git", adminDir));

	// Test if the linked worktree admin directory can be found (**WITH** trailing path delimiter)
	adminDir = g_AdminDirMap.GetWorktreeAdminDir(CPathUtils::BuildPathWithPathDelimiter(m_LinkedWorkTreePath));
	EXPECT_TRUE(CPathUtils::IsSamePath(CPathUtils::BuildPathWithPathDelimiter(m_MainWorkTreePath) + L".git\\worktrees\\LinkedWorkTree", adminDir));

	// Test if the linked worktree admin directory can be found (**WITHOUT** trailing path delimiter)
	adminDir = g_AdminDirMap.GetWorktreeAdminDir(m_LinkedWorkTreePath);
	EXPECT_TRUE(CPathUtils::IsSamePath(CPathUtils::BuildPathWithPathDelimiter(m_MainWorkTreePath) + L".git\\worktrees\\LinkedWorkTree", adminDir));

	// Test reverse lookup on linked worktree admin directory (**WITH** trailing path delimiter)
	workDir = g_AdminDirMap.GetWorkingCopy(CPathUtils::BuildPathWithPathDelimiter(m_MainWorkTreePath) + L".git\\worktrees\\LinkedWorkTree\\");
	EXPECT_TRUE(CPathUtils::IsSamePath(m_LinkedWorkTreePath, workDir));

	// Test reverse lookup on linked worktree admin directory (**WITHOUT** trailing path delimiter)
	workDir = g_AdminDirMap.GetWorkingCopy(CPathUtils::BuildPathWithPathDelimiter(m_MainWorkTreePath) + L".git\\worktrees\\LinkedWorkTree");
	EXPECT_TRUE(CPathUtils::IsSamePath(m_LinkedWorkTreePath, workDir));

	// Test if the sub-module admin directory can be found (**WITH** trailing path delimiter)
	adminDir = g_AdminDirMap.GetAdminDir(CPathUtils::BuildPathWithPathDelimiter(m_MainWorkTreePath) + L"sub1\\");
	EXPECT_TRUE(CPathUtils::IsSamePath(CPathUtils::BuildPathWithPathDelimiter(m_MainWorkTreePath) + L".git\\modules\\sub1", adminDir));

	// Test if the sub-module admin directory can be found (**WITHOUT** trailing path delimiter)
	adminDir = g_AdminDirMap.GetAdminDir(CPathUtils::BuildPathWithPathDelimiter(m_MainWorkTreePath) + L"sub1");
	EXPECT_TRUE(CPathUtils::IsSamePath(CPathUtils::BuildPathWithPathDelimiter(m_MainWorkTreePath) + L".git\\modules\\sub1", adminDir));

	// Test if reverse lookup on submodule works (**WITH** trailing path delimiter)
	workDir = g_AdminDirMap.GetWorkingCopy(CPathUtils::BuildPathWithPathDelimiter(m_MainWorkTreePath) + L".git\\modules\\sub1\\");
	EXPECT_TRUE(CPathUtils::IsSamePath(CPathUtils::BuildPathWithPathDelimiter(m_MainWorkTreePath) + L"sub1", workDir));

	// Test if reverse lookup on submodule works (**WITHOUT** trailing path delimiter)
	workDir = g_AdminDirMap.GetWorkingCopy(CPathUtils::BuildPathWithPathDelimiter(m_MainWorkTreePath) + L".git\\modules\\sub1");
	EXPECT_TRUE(CPathUtils::IsSamePath(CPathUtils::BuildPathWithPathDelimiter(m_MainWorkTreePath) + L"sub1", workDir));
}

namespace
{
	const std::string HASH1 = "0123456789abcdef0123456789abcdef01234567";
	const std::string HASH2 = "abcdef0123456789abcdef0123456789abcdef01";
	const std::string HASH256 = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

	const std::string SORTED_HEADER = "# pack-refs with: peeled fully-peeled sorted \n";
	const std::string UNSORTED_HEADER = "# pack-refs with: peeled fully-peeled \n";

	std::string PackedRef(const std::string& hash, const std::string& ref)
	{
		return hash + " " + ref + "\n";
	}

	struct PackedRefsTestCase
	{
		const char* name;
		std::optional<std::string> content;
		int expectedResult = 0;
		std::string expectedHash{};
		bool sha256 = false;
	};
}

class MockGitHeadFileList : public CGitHeadFileList
{
public:
	MOCK_METHOD(int, ReadTree, (bool ignoreCase), (override));
};

class CGitHeadFileListPackedRefsTest : public testing::TestWithParam<PackedRefsTestCase>
{
protected:
	CAutoTempDir m_Dir;

	void SetUp() override
	{
		const auto gitDir = m_Dir.GetTempDir() + L"\\.git";
		ASSERT_TRUE(::CreateDirectory(gitDir, nullptr));
		if (GetParam().sha256)
		ASSERT_TRUE(CStringUtils::WriteStringToTextFile(gitDir + L"\\config", L"[extensions]\n\tobjectformat=sha256\n"));
		ASSERT_TRUE(CStringUtils::WriteStringToTextFile(gitDir + L"\\HEAD", L"ref: refs/heads/main\n"));
		if (GetParam().content)
			ASSERT_TRUE(CStringUtils::WriteStringToTextFile(gitDir + L"\\packed-refs", CUnicodeUtils::StdGetUnicode(GetParam().content.value()).c_str()));
	}
};

INSTANTIATE_TEST_SUITE_P(
	GitIndex,
	CGitHeadFileListPackedRefsTest,
	testing::Values(
		PackedRefsTestCase{
			"MissingFile",
			std::nullopt
		},
		PackedRefsTestCase{
			"EmptyFile",
			""
		},
		PackedRefsTestCase{
			"HeaderOnly",
			SORTED_HEADER
		},
		PackedRefsTestCase{
			"SHA1",
			PackedRef(HASH1, "refs/heads/main"),
			0, HASH1
		},
		PackedRefsTestCase{
			"SHA1ButSHA256",
			PackedRef(HASH1, "refs/heads/main"),
			-1, "", true
		},
		PackedRefsTestCase{
			"SHA256",
			PackedRef(HASH256, "refs/heads/main"),
			0, HASH256, true
		},
		PackedRefsTestCase{
			"SHA256ButNoSHA256",
			PackedRef(HASH256, "refs/heads/main"),
			-1
		},
		PackedRefsTestCase{
			"SortedRefs",
			SORTED_HEADER +
			PackedRef(HASH2, "refs/heads/develop") +
			PackedRef(HASH1, "refs/heads/main") +
			PackedRef(HASH2, "refs/heads/master"),
			0, HASH1
		},
		PackedRefsTestCase{
			"UnsortedRefsWithoutHeader",
			PackedRef(HASH2, "refs/heads/zulu") +
			PackedRef(HASH1, "refs/heads/main"),
			0, HASH1
		},
		PackedRefsTestCase{
			"UnsortedRefsWithHeader",
			UNSORTED_HEADER +
			PackedRef(HASH2, "refs/heads/zulu") +
			PackedRef(HASH1, "refs/heads/main"),
			0, HASH1
		},
		// Deliberately falsely marked as sorted to exercise early termination.
		PackedRefsTestCase{
			"SortedEarlyTermination",
			SORTED_HEADER +
			PackedRef(HASH2, "refs/heads/zulu") +
			PackedRef(HASH1, "refs/heads/main")
		},
		PackedRefsTestCase{
			"InvalidStart",
			"# comment\n" +
			PackedRef(HASH1, "refs/heads/main"),
			-1
		},
		PackedRefsTestCase{
			"EmptyLine",
			SORTED_HEADER +
			PackedRef(HASH1, "refs/heads/develop") +
			"\n" +
			PackedRef(HASH1, "refs/heads/main"),
			-1
		},
		PackedRefsTestCase{
			"SkipPeeledRefs",
			UNSORTED_HEADER +
			PackedRef(HASH2, "refs/tags/v1.0") +
			"^" + HASH2 + "\n" +
			PackedRef(HASH1, "refs/heads/main"),
			0, HASH1
		},
		PackedRefsTestCase{
			"ExactMatch",
			PackedRef(HASH2, "refs/heads/main-old") +
			PackedRef(HASH2, "refs/heads/ma") +
			PackedRef(HASH1, "refs/heads/main"),
			0, HASH1
		},
		PackedRefsTestCase{
			"CaseSensitive",
			PackedRef(HASH2, "refs/heads/Main") +
			PackedRef(HASH1, "refs/heads/main"),
			0, HASH1
		},
		PackedRefsTestCase{
			"CaseMismatch",
			PackedRef(HASH2, "refs/heads/Main")
		},
		PackedRefsTestCase{
			"RefNotFound",
			PackedRef(HASH2, "refs/heads/develop")
		},
		PackedRefsTestCase{
			"InvalidHashLength",
			PackedRef("1234", "refs/heads/main"),
			-1
		},
		PackedRefsTestCase{
			"InvalidHexCharacters",
			PackedRef(std::string(2 * GIT_HASH_SHA1_SIZE, 'z'), "refs/heads/main"),
			-1
		},
		PackedRefsTestCase{
			"ZeroHash",
			PackedRef(std::string(2 * GIT_HASH_SHA1_SIZE, '0'), "refs/heads/main"),
			-1
		},
		PackedRefsTestCase{
			"Tab",
			HASH2 + "\trefs/heads/main",
			-1
		},
		PackedRefsTestCase{
			"NoSpace",
			HASH2 + "refs/heads/main",
			-1
		},
		PackedRefsTestCase{
			"NoTrailingNewline",
			HASH2 + " refs/heads/main",
			-1
		},
		PackedRefsTestCase{
			"InvalidLine",
			"invalid\n" + 
			HASH2 + " refs/heads/main",
			-1
		},
		PackedRefsTestCase{
			"PeeledRefWithoutTrailingNewline",
			PackedRef(HASH2, "refs/tags/v1.0") +
			"^" + HASH1,
			-1
		},
		PackedRefsTestCase{
			"TruncatedHash",
			"0123456789abcdef",
			-1
		},
		PackedRefsTestCase{
			"TruncatedLineWithSpace",
			HASH1 + " ",
			-1
		},
		PackedRefsTestCase{
			"TruncatedLine",
			HASH1,
			-1
		}
	),
	[](const testing::TestParamInfo<PackedRefsTestCase>& info)
	{
		return info.param.name;
	});

TEST_P(CGitHeadFileListPackedRefsTest, ReadHeadHash)
{
	const auto& param = GetParam();

	MockGitHeadFileList head;
	if (!param.expectedHash.empty() && param.expectedResult == 0)
		EXPECT_CALL(head, ReadTree(false)).WillOnce(::testing::Return(0));
	ASSERT_EQ(param.expectedResult, head.ReadHeadHashAndTree(m_Dir.GetTempDir(), false));

	if (param.expectedHash.empty())
		EXPECT_TRUE(head.GetHEADHash().IsEmpty());
	else
	{
		const std::wstring expected(param.expectedHash.begin(), param.expectedHash.end());
		EXPECT_STREQ(expected.c_str(), head.GetHEADHash().ToString());
	}
}
