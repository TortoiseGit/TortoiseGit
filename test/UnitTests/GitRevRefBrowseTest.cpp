// TortoiseGit - a Windows shell extension for easy version control

// Copyright (C) 2015-2020, 2024, 2026 - TortoiseGit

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
#include "GitRevRefBrowser.h"
#include "GitTestHashMapping.h"

class GitRevRefBrowserCBasicGitWithTestRepoFixture : public CBasicGitWithTestRepoFixture
{
};

class GitRevRefBrowserCBasicGitWithTestRepoBareFixture : public CBasicGitWithTestRepoBareFixture
{
};

class GitRevRefBrowserCBasicGitWithTestReftableRepoFixture : public CBasicGitWithTestRepoFixture
{
public:
	GitRevRefBrowserCBasicGitWithTestReftableRepoFixture() : CBasicGitWithTestRepoFixture(L"git-repo1.reftable") {};
};

class GitRevRefBrowserCBasicGitWithTestSHA256RepoFixture : public CBasicGitWithTestRepoFixture
{
public:
	GitRevRefBrowserCBasicGitWithTestSHA256RepoFixture() : CBasicGitWithTestRepoFixture(L"git-repo1.sha256") {};
};

INSTANTIATE_TEST_SUITE_P(GitRevRefBrowser, GitRevRefBrowserCBasicGitWithTestRepoFixture, testing::Values(GIT_CLI, LIBGIT2), GitBackendName);
INSTANTIATE_TEST_SUITE_P(GitRevRefBrowser, GitRevRefBrowserCBasicGitWithTestRepoBareFixture, testing::Values(GIT_CLI, LIBGIT2), GitBackendName);
INSTANTIATE_TEST_SUITE_P(GitRevRefBrowser, GitRevRefBrowserCBasicGitWithTestReftableRepoFixture, testing::Values(GIT_CLI, LIBGIT2), GitBackendName);
INSTANTIATE_TEST_SUITE_P(GitRevRefBrowser, GitRevRefBrowserCBasicGitWithTestSHA256RepoFixture, testing::Values(GIT_CLI, LIBGIT2), GitBackendName);

static void GetGitRevRefMap(const bool hasTreeRef, const GIT_HASH_TYPE hashType)
{
	g_Git.SetConfigValue(L"branch.master.description", L"test");
	g_Git.SetConfigValue(L"branch.subdir/branch.description", L"multi\nline");

	MAP_REF_GITREVREFBROWSER refMap;
	CString err;
	EXPECT_EQ(0, GitRevRefBrowser::GetGitRevRefMap(refMap, 0, err));
	EXPECT_STREQ(L"", err);
	EXPECT_EQ(hasTreeRef ? 14U : 13U, refMap.size());

	GitRevRefBrowser rev = refMap[L"refs/heads/master"];
	EXPECT_STREQ(TestHash(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", hashType), rev.m_CommitHash.ToString());
	EXPECT_STREQ(L"Sven Strickroth", rev.GetAuthorName());
	EXPECT_STREQ(L"2015-03-07 18:03:58", rev.GetAuthorDate().FormatGmt(L"%Y-%m-%d %H:%M:%S"));
	EXPECT_STREQ(L"Sven Strickroth", rev.GetCommitterName());
	EXPECT_STREQ(L"2015-03-07 18:03:58", rev.GetCommitterDate().FormatGmt(L"%Y-%m-%d %H:%M:%S"));
	EXPECT_STREQ(L"Changed ASCII file", rev.GetSubject());
	EXPECT_STREQ(L"refs/remotes/origin/master", rev.m_UpstreamRef);
	EXPECT_STREQ(L"test", rev.m_Description);
	EXPECT_TRUE(rev.IsCommit());

	rev = refMap[L"refs/heads/signed-commit"];
	EXPECT_STREQ(TestHash(L"4c5c93d2a0b368bc4570d5ec02ab03b9c4334d44", hashType), rev.m_CommitHash.ToString());
	EXPECT_STREQ(L"Sven Strickroth", rev.GetAuthorName());
	EXPECT_STREQ(L"2015-03-16 12:52:29", rev.GetAuthorDate().FormatGmt(L"%Y-%m-%d %H:%M:%S"));
	EXPECT_STREQ(L"Sven Strickroth", rev.GetCommitterName());
	EXPECT_STREQ(L"2015-03-16 13:06:08", rev.GetCommitterDate().FormatGmt(L"%Y-%m-%d %H:%M:%S"));
	EXPECT_STREQ(L"Several actions", rev.GetSubject());
	EXPECT_STREQ(L"", rev.m_UpstreamRef);
	EXPECT_STREQ(L"", rev.m_Description);
	EXPECT_TRUE(rev.IsCommit());

	rev = refMap[L"refs/tags/also-signed"];
	EXPECT_STREQ(TestHash(L"e89cb722e0f9b2eb763bb059dc099ee6c502a6d8", hashType), rev.m_CommitHash.ToString());
	EXPECT_STREQ(L"Sven Strickroth", rev.GetAuthorName());
	EXPECT_STREQ(L"2015-03-04 17:45:40", rev.GetAuthorDate().FormatGmt(L"%Y-%m-%d %H:%M:%S"));
	EXPECT_STREQ(L"Sven Strickroth", rev.GetCommitterName());
	EXPECT_STREQ(L"2015-03-04 17:45:40", rev.GetCommitterDate().FormatGmt(L"%Y-%m-%d %H:%M:%S"));
	EXPECT_STREQ(L"Also signed", rev.GetSubject());
	EXPECT_STREQ(L"", rev.m_UpstreamRef);
	EXPECT_STREQ(L"", rev.m_Description);

	rev = refMap[L"refs/heads/subdir/branch"];
	EXPECT_STREQ(TestHash(L"31ff87c86e9f6d3853e438cb151043f30f09029a", hashType), rev.m_CommitHash.ToString());
	EXPECT_STREQ(L"Sven Strickroth", rev.GetAuthorName());
	EXPECT_STREQ(L"2015-03-16 12:52:29", rev.GetAuthorDate().FormatGmt(L"%Y-%m-%d %H:%M:%S")); // used here, because author and commit time differ
	EXPECT_STREQ(L"a", rev.GetCommitterName());
	EXPECT_STREQ(L"2017-07-29 15:05:49", rev.GetCommitterDate().FormatGmt(L"%Y-%m-%d %H:%M:%S")); // used here, because author and commit time differ
	EXPECT_STREQ(L"Several actions", rev.GetSubject());
	EXPECT_STREQ(L"", rev.m_UpstreamRef);
	EXPECT_STREQ(L"multi\nline", rev.m_Description);

	if (hasTreeRef)
	{
		rev = refMap[L"refs/heads/tree-ref"];
		EXPECT_STREQ(TestHash(L"f4c67ced4099e490f2bd728dbc78a82582aa5ec4", hashType), rev.m_CommitHash.ToString());
		EXPECT_STREQ(L"", rev.GetAuthorName());
		EXPECT_EQ(0, rev.GetAuthorDate().GetTime());
		EXPECT_STREQ(L"", rev.GetCommitterName());
		EXPECT_EQ(0, rev.GetCommitterDate().GetTime());
		EXPECT_STREQ(L"", rev.GetSubject());
		EXPECT_FALSE(rev.IsCommit());
		EXPECT_STREQ(L"", rev.m_UpstreamRef);
	}

	refMap.clear();
	EXPECT_EQ(0, GitRevRefBrowser::GetGitRevRefMap(refMap, 0, err, [](const CString& refName) { return CStringUtils::StartsWith(refName, L"refs/heads/"); }));
	EXPECT_STREQ(L"", err);
	EXPECT_EQ(hasTreeRef ? 7U : 6U, refMap.size());
	EXPECT_TRUE(refMap.find(L"refs/heads/master") != refMap.end());
	for (auto it = refMap.cbegin(); it != refMap.cend(); ++it)
		EXPECT_TRUE(CStringUtils::StartsWith(it->first, L"refs/heads/")) << "it->first=\"" << it->first << "\" failed";

	refMap.clear();
	EXPECT_EQ(0, GitRevRefBrowser::GetGitRevRefMap(refMap, 1, err));
	EXPECT_STREQ(L"", err);
	EXPECT_EQ(7U, refMap.size());
	for (const auto& branch : { L"refs/heads/master", L"refs/heads/master2", L"refs/remotes/origin/HEAD", L"refs/remotes/origin/master", L"refs/tags/all-files-signed", L"refs/tags/also-signed", L"refs/tags/normal-tag" })
		EXPECT_TRUE(refMap.find(branch) != refMap.end()) << "branch=\"" << branch << "\" failed";

	refMap.clear();
	EXPECT_EQ(0, GitRevRefBrowser::GetGitRevRefMap(refMap, 2, err));
	EXPECT_STREQ(L"", err);
	EXPECT_EQ(6U, refMap.size());
	EXPECT_TRUE(refMap.find(L"refs/heads/master") == refMap.end());
	for (const auto& branch : { L"refs/heads/forconflict", L"refs/heads/signed-commit", L"refs/heads/simple-conflict", L"refs/heads/subdir/branch", L"refs/notes/commits", L"refs/stash" })
		EXPECT_TRUE(refMap.find(branch) != refMap.end()) << "branch=\"" << branch << "\" failed";
}

TEST_P(GitRevRefBrowserCBasicGitWithTestRepoFixture, GetGitRevRefMap)
{
	GetGitRevRefMap(true, GIT_HASH_TYPE::GIT_HASH_SHA1);
}

TEST_P(GitRevRefBrowserCBasicGitWithTestRepoBareFixture, GetGitRevRefMap)
{
	GetGitRevRefMap(true, GIT_HASH_TYPE::GIT_HASH_SHA1);
}

TEST_P(GitRevRefBrowserCBasicGitWithTestReftableRepoFixture, GetGitRevRefMap)
{
	GetGitRevRefMap(false, GIT_HASH_TYPE::GIT_HASH_SHA1);
}

TEST_P(GitRevRefBrowserCBasicGitWithTestSHA256RepoFixture, GetGitRevRefMap)
{
	GetGitRevRefMap(false, GIT_HASH_TYPE::GIT_HASH_SHA256);
}
