// TortoiseGit - a Windows shell extension for easy version control

// Copyright (C) 2015, 2017-2020, 2023, 2025-2026 - TortoiseGit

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
#include "GitTestHashMapping.h"
#include "LogDlgHelper.h"

class CLogDataVectorCBasicGitWithTestRepoFixture : public CBasicGitWithTestRepoFixture
{
};
class CLogDataVectorCBasicGitWithSHA256TestRepoFixture : public CBasicGitWithTestRepoFixture
{
public:
	CLogDataVectorCBasicGitWithSHA256TestRepoFixture() : CBasicGitWithTestRepoFixture(L"git-repo1.sha256") {};
};

class CLogDataVectorCBasicGitWithEmptyRepositoryFixturee : public CBasicGitWithEmptyRepositoryFixture
{
};

class CLogDataVectorCBasicGitWithEmptySHA256RepositoryFixture : public CBasicGitWithEmptyRepositoryFixture
{
public:
	CLogDataVectorCBasicGitWithEmptySHA256RepositoryFixture() : CBasicGitWithEmptyRepositoryFixture(L"sha256") {};
};

class CLogDataVectorCBasicGitWithTestRepoBareFixture : public CBasicGitWithTestRepoBareFixture
{
};

class CLogDataVectorCBasicGitWithEmptyBareRepositoryFixturee : public CBasicGitWithEmptyBareRepositoryFixture
{
};

INSTANTIATE_TEST_SUITE_P(CLogDataVector, CLogDataVectorCBasicGitWithTestRepoFixture, testing::Values(LIBGIT), GitBackendName);
INSTANTIATE_TEST_SUITE_P(CLogDataVector, CLogDataVectorCBasicGitWithTestRepoBareFixture, testing::Values(LIBGIT), GitBackendName);
INSTANTIATE_TEST_SUITE_P(CLogDataVector, CLogDataVectorCBasicGitWithEmptyRepositoryFixturee, testing::Values(LIBGIT), GitBackendName);
INSTANTIATE_TEST_SUITE_P(CLogDataVector, CLogDataVectorCBasicGitWithEmptyBareRepositoryFixturee, testing::Values(LIBGIT), GitBackendName);
INSTANTIATE_TEST_SUITE_P(CLogDataVector, CLogDataVectorCBasicGitWithSHA256TestRepoFixture, testing::Values(LIBGIT), GitBackendName);
INSTANTIATE_TEST_SUITE_P(CLogDataVector, CLogDataVectorCBasicGitWithEmptySHA256RepositoryFixture, testing::Values(LIBGIT), GitBackendName);

TEST(CLogDataVector, Empty)
{
	CLogDataVector logDataVector;
	logDataVector.m_logOrderBy = CGit::LOG_ORDER_TOPOORDER;

	EXPECT_EQ(0U, logDataVector.size());
	EXPECT_EQ(0U, logDataVector.m_HashMap.size());
}

TEST(CLogCache, GetCacheData) // TODO
{
	CLogCache logCache;
	EXPECT_EQ(0U, logCache.m_HashMap.size());
	CGitHash hash1= CGitHash::FromHexStr(L"4c5c93d2a0b368bc4570d5ec02ab03b9c4334d44", GIT_HASH_TYPE::GIT_HASH_SHA1);
	GitRevLoglist* pRev = logCache.GetCacheData(hash1);
	ASSERT_TRUE(pRev);
	EXPECT_EQ(hash1, pRev->m_CommitHash);
	EXPECT_EQ(1U, logCache.m_HashMap.size());

	CGitHash hash2= CGitHash::FromHexStr(L"dead91b4aedeaddeaddead2a56d3c473c705dead", GIT_HASH_TYPE::GIT_HASH_SHA1);
	pRev = logCache.GetCacheData(hash2);
	ASSERT_TRUE(pRev);
	EXPECT_EQ(hash2, pRev->m_CommitHash);
	EXPECT_EQ(2U, logCache.m_HashMap.size());
}

TEST(CLogCache, ClearAllParent)
{
	CLogCache logCache;
	CGitHash hash1 = CGitHash::FromHexStr(L"4c5c93d2a0b368bc4570d5ec02ab03b9c4334d44", GIT_HASH_TYPE::GIT_HASH_SHA1);
	GitRevLoglist* pRev = logCache.GetCacheData(hash1);
	ASSERT_TRUE(pRev);
	pRev->m_ParentHash.push_back(CGitHash::FromHexStr(L"0000000000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1));
	EXPECT_EQ(1U, pRev->m_ParentHash.size());
	pRev->m_Lanes.push_back(Lanes::LaneType::ACTIVE);
	pRev->m_Lanes.push_back(Lanes::LaneType::NOT_ACTIVE);
	pRev->m_Lanes.push_back(Lanes::LaneType::MERGE_FORK);
	EXPECT_EQ(3U, pRev->m_Lanes.size());
	CGitHash hash2 = CGitHash::FromHexStr(L"dead91b4aedeaddeaddead2a56d3c473c705dead", GIT_HASH_TYPE::GIT_HASH_SHA1);
	pRev = logCache.GetCacheData(hash2);
	ASSERT_TRUE(pRev);
	pRev->m_ParentHash.push_back(CGitHash::FromHexStr(L"1111111111111111111111111111111111111111", GIT_HASH_TYPE::GIT_HASH_SHA1));
	pRev->m_ParentHash.push_back(CGitHash::FromHexStr(L"1111111111111111111111111111111111111112", GIT_HASH_TYPE::GIT_HASH_SHA1));
	EXPECT_EQ(2U, pRev->m_ParentHash.size());
	pRev->m_Lanes.push_back(Lanes::LaneType::MERGE_FORK_R);
	EXPECT_EQ(1U, pRev->m_Lanes.size());

	logCache.ClearAllParent();
	pRev = logCache.GetCacheData(hash1);
	ASSERT_TRUE(pRev);
	EXPECT_EQ(0U, pRev->m_ParentHash.size());
	EXPECT_EQ(0U, pRev->m_Lanes.size());

	pRev = logCache.GetCacheData(hash2);
	ASSERT_TRUE(pRev);
	EXPECT_EQ(0U, pRev->m_ParentHash.size());
	EXPECT_EQ(0U, pRev->m_Lanes.size());
}

TEST(CLogCache, ClearAllLanes)
{
	CLogCache logCache;
	CGitHash hash1 = CGitHash::FromHexStr(L"4c5c93d2a0b368bc4570d5ec02ab03b9c4334d44", GIT_HASH_TYPE::GIT_HASH_SHA1);
	GitRevLoglist* pRev = logCache.GetCacheData(hash1);
	ASSERT_TRUE(pRev);
	pRev->m_ParentHash.push_back(CGitHash::FromHexStr(L"0000000000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1));
	EXPECT_EQ(1U, pRev->m_ParentHash.size());
	pRev->m_Lanes.push_back(Lanes::LaneType::ACTIVE);
	pRev->m_Lanes.push_back(Lanes::LaneType::NOT_ACTIVE);
	pRev->m_Lanes.push_back(Lanes::LaneType::MERGE_FORK);
	EXPECT_EQ(3U, pRev->m_Lanes.size());
	CGitHash hash2 = CGitHash::FromHexStr(L"dead91b4aedeaddeaddead2a56d3c473c705dead", GIT_HASH_TYPE::GIT_HASH_SHA1);
	pRev = logCache.GetCacheData(hash2);
	ASSERT_TRUE(pRev);
	pRev->m_ParentHash.push_back(CGitHash::FromHexStr(L"1111111111111111111111111111111111111111", GIT_HASH_TYPE::GIT_HASH_SHA1));
	pRev->m_ParentHash.push_back(CGitHash::FromHexStr(L"1111111111111111111111111111111111111112", GIT_HASH_TYPE::GIT_HASH_SHA1));
	EXPECT_EQ(2U, pRev->m_ParentHash.size());
	pRev->m_Lanes.push_back(Lanes::LaneType::MERGE_FORK_R);
	EXPECT_EQ(1U, pRev->m_Lanes.size());

	logCache.ClearAllLanes();
	pRev = logCache.GetCacheData(hash1);
	ASSERT_TRUE(pRev);
	EXPECT_EQ(1U, pRev->m_ParentHash.size());
	EXPECT_EQ(0U, pRev->m_Lanes.size());

	pRev = logCache.GetCacheData(hash2);
	ASSERT_TRUE(pRev);
	EXPECT_EQ(2U, pRev->m_ParentHash.size());
	EXPECT_EQ(0U, pRev->m_Lanes.size());
}

static void ParserFromLogTests(GIT_HASH_TYPE hashType)
{
	CLogCache logCache;
	CLogDataVector logDataVector;
	logDataVector.m_logOrderBy = CGit::LOG_ORDER_TOPOORDER;
	logDataVector.SetLogCache(&logCache);

	EXPECT_EQ(0, logDataVector.ParserFromLog());
	EXPECT_EQ(12U, logDataVector.size());
	EXPECT_EQ(12U, logDataVector.m_HashMap.size());
	EXPECT_EQ(12U, logCache.m_HashMap.size());

	logCache.m_HashMap.clear();
	logDataVector.ClearAll();
	EXPECT_EQ(0U, logDataVector.size());
	EXPECT_EQ(0U, logDataVector.m_HashMap.size());
	EXPECT_EQ(0U, logCache.m_HashMap.size());

	EXPECT_EQ(0, logDataVector.ParserFromLog(nullptr, 5));
	ASSERT_EQ(5U, logDataVector.size());
	EXPECT_EQ(5U, logDataVector.m_HashMap.size());
	EXPECT_EQ(5U, logCache.m_HashMap.size());
	EXPECT_STREQ(L"Changed ASCII file", logDataVector.GetGitRevAt(0).GetSubject());
	EXPECT_STREQ(TestHash(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", hashType), logDataVector.GetGitRevAt(0).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"49ecdfff36bfe2b9b499b33e5034f427e2fa54dd", hashType), logDataVector.GetGitRevAt(2).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"560deea87853158b22d0c0fd73f60a458d47838a", hashType), logDataVector.GetGitRevAt(4).m_CommitHash.ToString());

	logCache.m_HashMap.clear();
	logDataVector.ClearAll();
	EXPECT_EQ(0, logDataVector.ParserFromLog(nullptr, 0, CGit::LOG_INFO_ALL_BRANCH));
	ASSERT_EQ(24U, logDataVector.size());
	EXPECT_EQ(24U, logDataVector.m_HashMap.size());
	EXPECT_EQ(24U, logCache.m_HashMap.size());
	EXPECT_STREQ(TestHash(L"31ff87c86e9f6d3853e438cb151043f30f09029a", hashType), logDataVector.GetGitRevAt(0).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"4c5c93d2a0b368bc4570d5ec02ab03b9c4334d44", hashType), logDataVector.GetGitRevAt(1).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"4517b91ee8f7497d40cf93d112f12196a7cec995", hashType), logDataVector.GetGitRevAt(12).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"c5b89de0335fd674e2e421ac4543098cb2f22cde", hashType), logDataVector.GetGitRevAt(15).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"844309789a13614b52d5e7cbfe6350dd73d1dc72", hashType), logDataVector.GetGitRevAt(23).m_CommitHash.ToString());

	logCache.m_HashMap.clear();
	logCache.m_HashMap.clear();
	logDataVector.ClearAll();
	CString range = L"master2..master";
	EXPECT_EQ(0, logDataVector.ParserFromLog(nullptr, 0, 0, &range));
	ASSERT_EQ(2U, logDataVector.size());
	EXPECT_EQ(2U, logDataVector.m_HashMap.size());
	EXPECT_EQ(2U, logCache.m_HashMap.size());
	EXPECT_STREQ(TestHash(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", hashType), logDataVector.GetGitRevAt(0).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"1fc3c9688e27596d8717b54f2939dc951568f6cb", hashType), logDataVector.GetGitRevAt(1).m_CommitHash.ToString());

	logCache.m_HashMap.clear();
	logDataVector.ClearAll();
	EXPECT_EQ(0, logDataVector.ParserFromLog(nullptr, 0, CGit::LOG_INFO_ALL_BRANCH, &range)); // useless test?, all branches has higher precedence
	ASSERT_EQ(24U, logDataVector.size());
	EXPECT_EQ(24U, logDataVector.m_HashMap.size());
	EXPECT_EQ(24U, logCache.m_HashMap.size());

	logCache.m_HashMap.clear();
	logDataVector.ClearAll();
	CTGitPath path(L"does-not-exist.txt");
	EXPECT_EQ(0, logDataVector.ParserFromLog(&path));
	EXPECT_EQ(0U, logDataVector.size());
	EXPECT_EQ(0U, logDataVector.m_HashMap.size());
	EXPECT_EQ(0U, logCache.m_HashMap.size());

	logCache.m_HashMap.clear();
	logDataVector.ClearAll();
	path = CTGitPath(L"copy/utf16-be-bom.txt");
	EXPECT_EQ(0, logDataVector.ParserFromLog(&path));
	ASSERT_EQ(2U, logDataVector.size());
	EXPECT_EQ(2U, logDataVector.m_HashMap.size());
	EXPECT_EQ(2U, logCache.m_HashMap.size());
	EXPECT_STREQ(TestHash(L"49ecdfff36bfe2b9b499b33e5034f427e2fa54dd", hashType), logDataVector.GetGitRevAt(0).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"560deea87853158b22d0c0fd73f60a458d47838a", hashType), logDataVector.GetGitRevAt(1).m_CommitHash.ToString());

	logCache.m_HashMap.clear();
	logDataVector.ClearAll();
	EXPECT_EQ(0, logDataVector.ParserFromLog(&path, 0, CGit::LOG_INFO_FOLLOW));
	ASSERT_EQ(4U, logDataVector.size());
	EXPECT_EQ(4U, logDataVector.m_HashMap.size());
	EXPECT_EQ(4U, logCache.m_HashMap.size());
	EXPECT_STREQ(TestHash(L"49ecdfff36bfe2b9b499b33e5034f427e2fa54dd", hashType), logDataVector.GetGitRevAt(0).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"560deea87853158b22d0c0fd73f60a458d47838a", hashType), logDataVector.GetGitRevAt(1).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"ff1fbef1a54a9849afd4a5e94d2ca4d80d5b96c2", hashType), logDataVector.GetGitRevAt(3).m_CommitHash.ToString());

	logCache.m_HashMap.clear();
	logDataVector.ClearAll();
	range = TestHash(L"4c5c93d2a0b368bc4570d5ec02ab03b9c4334d44", hashType);
	EXPECT_EQ(0, logDataVector.ParserFromLog(&path, 0, CGit::LOG_INFO_FOLLOW, &range));
	ASSERT_EQ(3U, logDataVector.size());
	EXPECT_EQ(3U, logDataVector.m_HashMap.size());
	EXPECT_EQ(3U, logCache.m_HashMap.size());
	EXPECT_STREQ(TestHash(L"560deea87853158b22d0c0fd73f60a458d47838a", hashType), logDataVector.GetGitRevAt(0).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"a9d53b535cb49640a6099860ac4999f5a0857b91", hashType), logDataVector.GetGitRevAt(1).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"ff1fbef1a54a9849afd4a5e94d2ca4d80d5b96c2", hashType), logDataVector.GetGitRevAt(2).m_CommitHash.ToString());

	// check whether libgit ref_cache is correctly invalidated
	EXPECT_GIT_RUN_OK_EMPTY(g_Git, L"git.exe branch -D simple-conflict"); // normal ref in refs/heads
	logCache.m_HashMap.clear();
	logDataVector.ClearAll();
	EXPECT_EQ(0, logDataVector.ParserFromLog(nullptr, 0, CGit::LOG_INFO_ALL_BRANCH));
	ASSERT_EQ(23U, logDataVector.size());
	EXPECT_EQ(23U, logDataVector.m_HashMap.size());
	EXPECT_EQ(23U, logCache.m_HashMap.size());
	EXPECT_STREQ(TestHash(L"31ff87c86e9f6d3853e438cb151043f30f09029a", hashType), logDataVector.GetGitRevAt(0).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"4c5c93d2a0b368bc4570d5ec02ab03b9c4334d44", hashType), logDataVector.GetGitRevAt(1).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"4517b91ee8f7497d40cf93d112f12196a7cec995", hashType), logDataVector.GetGitRevAt(12).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"10385764a4d42d7428bbeb245015f8f338fc1e40", hashType), logDataVector.GetGitRevAt(15).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"844309789a13614b52d5e7cbfe6350dd73d1dc72", hashType), logDataVector.GetGitRevAt(22).m_CommitHash.ToString());
	EXPECT_TRUE(logDataVector.m_HashMap.find(TestGitHash(L"c5b89de0335fd674e2e421ac4543098cb2f22cde", hashType)) == logDataVector.m_HashMap.end());
	EXPECT_TRUE(logCache.m_HashMap.find(TestGitHash(L"c5b89de0335fd674e2e421ac4543098cb2f22cde", hashType)) == logCache.m_HashMap.end());
	EXPECT_GIT_RUN_OK_EMPTY(g_Git, L"git.exe branch -D forconflict"); // ref in packed-refs
	logCache.m_HashMap.clear();
	logDataVector.ClearAll();
	EXPECT_EQ(0, logDataVector.ParserFromLog(nullptr, 0, CGit::LOG_INFO_ALL_BRANCH));
	ASSERT_EQ(22U, logDataVector.size());
	EXPECT_EQ(22U, logDataVector.m_HashMap.size());
	EXPECT_EQ(22U, logCache.m_HashMap.size());
	EXPECT_STREQ(TestHash(L"31ff87c86e9f6d3853e438cb151043f30f09029a", hashType), logDataVector.GetGitRevAt(0).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"4c5c93d2a0b368bc4570d5ec02ab03b9c4334d44", hashType), logDataVector.GetGitRevAt(1).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"4517b91ee8f7497d40cf93d112f12196a7cec995", hashType), logDataVector.GetGitRevAt(12).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"b9ef30183497cdad5c30b88d32dc1bed7951dfeb", hashType), logDataVector.GetGitRevAt(15).m_CommitHash.ToString());
	EXPECT_STREQ(TestHash(L"844309789a13614b52d5e7cbfe6350dd73d1dc72", hashType), logDataVector.GetGitRevAt(21).m_CommitHash.ToString());
	EXPECT_TRUE(logDataVector.m_HashMap.find(TestGitHash(L"10385764a4d42d7428bbeb245015f8f338fc1e40", hashType)) == logDataVector.m_HashMap.end());
	EXPECT_TRUE(logCache.m_HashMap.find(TestGitHash(L"10385764a4d42d7428bbeb245015f8f338fc1e40", hashType)) == logCache.m_HashMap.end());
}

TEST_P(CLogDataVectorCBasicGitWithTestRepoFixture, ParserFromLog)
{
	ParserFromLogTests(g_Git.GetCurrentRepoHashType());
}

TEST_P(CLogDataVectorCBasicGitWithSHA256TestRepoFixture, ParserFromLog)
{
	ParserFromLogTests(g_Git.GetCurrentRepoHashType());
}

TEST_P(CLogDataVectorCBasicGitWithTestRepoBareFixture, ParserFromLog)
{
	ParserFromLogTests(g_Git.GetCurrentRepoHashType());
}

static void ParserFromLogTests_EmptyRepo()
{
	CLogCache logCache;
	CLogDataVector logDataVector;
	logDataVector.m_logOrderBy = CGit::LOG_ORDER_TOPOORDER;
	logDataVector.SetLogCache(&logCache);
	EXPECT_EQ(0, logDataVector.ParserFromLog());
	EXPECT_EQ(0U, logDataVector.size());
	EXPECT_EQ(0U, logDataVector.m_HashMap.size());
	EXPECT_EQ(0U, logCache.m_HashMap.size());
}

TEST_P(CLogDataVectorCBasicGitWithEmptyRepositoryFixturee, ParserFromLog)
{
	ParserFromLogTests_EmptyRepo();
}

TEST_P(CLogDataVectorCBasicGitWithEmptySHA256RepositoryFixture, ParserFromLog)
{
	ParserFromLogTests_EmptyRepo();
}

TEST_P(CLogDataVectorCBasicGitWithEmptyBareRepositoryFixturee, ParserFromLog)
{
	ParserFromLogTests_EmptyRepo();
}

static void FillTests(GIT_HASH_TYPE hashType)
{
	CLogCache logCache;
	CLogDataVector logDataVector;
	logDataVector.m_logOrderBy = CGit::LOG_ORDER_TOPOORDER;
	logDataVector.SetLogCache(&logCache);

	std::unordered_set<CGitHash> hashes;
	EXPECT_EQ(0, logDataVector.Fill(hashes));
	EXPECT_EQ(0U, logDataVector.size());
	EXPECT_EQ(0U, logCache.m_HashMap.size());

	hashes.insert(TestGitHash(L"35c91b4ae2f77f4f21a7aba56d3c473c705d89e6", hashType));
	logCache.m_HashMap.clear();
	logDataVector.ClearAll();
	EXPECT_EQ(0, logDataVector.Fill(hashes));
	ASSERT_EQ(1U, logDataVector.size());
	EXPECT_TRUE(logDataVector.GetGitRevAt(0).m_CommitHash.ToString() == TestHash(L"35c91b4ae2f77f4f21a7aba56d3c473c705d89e6", hashType));
	EXPECT_EQ(1U, logCache.m_HashMap.size());

	hashes.insert(TestGitHash(L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", hashType));
	logCache.m_HashMap.clear();
	logDataVector.ClearAll();
	EXPECT_EQ(0, logDataVector.Fill(hashes));
	EXPECT_EQ(2U, logDataVector.size());
	EXPECT_EQ(2U, logCache.m_HashMap.size());

	hashes.insert(TestSyntheticGitHash(L"dead91b4aedeaddeaddead2a56d3c473c705dead", hashType)); // non-existent commit
	logCache.m_HashMap.clear();
	logDataVector.ClearAll();
	EXPECT_EQ(-1, logDataVector.Fill(hashes));
	EXPECT_EQ(0U, logDataVector.size());
	// size of logCache.m_HashMap.size() depends on the order of the set
}

TEST_P(CLogDataVectorCBasicGitWithTestRepoFixture, Fill)
{
	FillTests(g_Git.GetCurrentRepoHashType());
}

TEST_P(CLogDataVectorCBasicGitWithTestRepoBareFixture, Fill)
{
	FillTests(g_Git.GetCurrentRepoHashType());
}

TEST_P(CLogDataVectorCBasicGitWithSHA256TestRepoFixture, Fill)
{
	FillTests(g_Git.GetCurrentRepoHashType());
}
