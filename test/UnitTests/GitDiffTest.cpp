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

#include "stdafx.h"
#include "RepositoryFixtures.h"
#include "GitDiff.h"
#include "GitDiffUI.h"

class RecordingDiffUI final : public IGitDiffUI
{
public:
	std::vector<GitDiffRequest> diffs;
	std::vector<SubmoduleDiffRequest> submodules;
	struct CommitRequest { bool hasPath; CString path, oldRev, newRev; };
	std::vector<CommitRequest> commits;
	bool launchOK = true, confirmMissing = false, selectOK = false, confirmUpdate = false;
	int missingCalls = 0, selectCalls = 0, updateQuestions = 0, refreshes = 0;
	CString selected, updated, missingFilename;
	bool LaunchDiff(const GitDiffRequest& r) override { diffs.push_back(r); return launchOK; }
	bool ConfirmSubmoduleUpdate(HWND) override { ++updateQuestions; return confirmUpdate; }
	void UpdateSubmodule(const CString& dir) override { updated = dir; }
	bool ConfirmMissingFile(HWND, const CString& filename) override { ++missingCalls; missingFilename = filename; return confirmMissing; }
	bool SelectFile(CString& file) override { ++selectCalls; if (selectOK) file = selected; return selectOK; }
	bool ShowSubmoduleDiff(HWND, const SubmoduleDiffRequest& r) override
	{
		submodules.push_back(r);
		if (refreshes > 0) { --refreshes; return true; }
		return false;
	}
	void ShowCommitDiff(HWND, const CTGitPath* p, const GitRev& oldRev, const GitRev& newRev) override
	{
		Record(p, oldRev.m_CommitHash.ToString(), newRev.m_CommitHash.ToString());
	}
	void ShowCommitDiff(HWND, const CTGitPath* p, const CString& oldRev, const CString& newRev) override
	{
		Record(p, oldRev, newRev);
	}

private:
	void Record(const CTGitPath* p, const CString& oldRev, const CString& newRev)
	{
		commits.push_back({ p != nullptr, p ? p->GetGitPathString() : CString(), oldRev, newRev });
	}
};

static void CheckContent(const CString& path, const std::string& expected)
{
	CFile file;
	ASSERT_TRUE(file.Open(path, CFile::modeRead | CFile::shareDenyNone));
	const auto size = file.GetLength();
	ASSERT_EQ(expected.size(), size);
	std::vector<char> content(static_cast<size_t>(size) + 1, 0);
	ASSERT_EQ(size, file.Read(content.data(), static_cast<UINT>(size)));
	EXPECT_STREQ(expected.data(), content.data());
}

static void CheckReadOnly(const CString& path)
{
	const auto attributes = GetFileAttributes(path);
	ASSERT_NE(INVALID_FILE_ATTRIBUTES, attributes);
	EXPECT_NE(0U, attributes & FILE_ATTRIBUTE_READONLY);
}

class GitDiffFixture : public CBasicGitFixture
{
protected:
	virtual GIT_HASH_TYPE GetHashType() const
	{
		return GIT_HASH_TYPE::GIT_HASH_SHA1;
	}

	CString GetInitCommand() const
	{
		return GetHashType() == GIT_HASH_TYPE::GIT_HASH_SHA256
			? L"git.exe init -q --object-format=sha256"
			: L"git.exe init -q --object-format=sha1";
	}

	void TestTwoCommits();
	void TestWorkingCopyBothDirections();
	void TestDiffNullCommittedAndWorkingCopy();
	void TestDiffCommitOverloads();
	void TestSubmoduleChangeTypes();

	RecordingDiffUI ui;
	CGitHash oldHash, newHash;
	void SetUp() override
	{
		ASSERT_NO_FATAL_FAILURE(CBasicGitFixture::SetUp());
		ASSERT_GIT_RUN_OK_EMPTY(m_Git, GetInitCommand());
		ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe config core.autocrlf false");
		ASSERT_NO_FATAL_FAILURE(Write(L"file.txt", "old"));
		ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add file.txt");
		ASSERT_NO_FATAL_FAILURE(Commit(L"old"));
		ASSERT_EQ(0, m_Git.GetHash(oldHash, L"HEAD"));
		ASSERT_NO_FATAL_FAILURE(Write(L"file.txt", "new"));
		ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add file.txt");
		ASSERT_NO_FATAL_FAILURE(Commit(L"new"));
		ASSERT_EQ(0, m_Git.GetHash(newHash, L"HEAD"));
	}
	void Write(const CString& name, std::string_view content)
	{
		CFile file;
		ASSERT_TRUE(file.Open(m_Dir.GetTempDir() + L"\\" + name, CFile::modeCreate | CFile::modeWrite));
		file.Write(content.data(), static_cast<UINT>(content.size()));
	}
	void Commit(const CString& subject)
	{
		ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe -c user.name=Dummy -c user.email=dummy@example.com commit -q -m " + CGit::QuoteParameter(subject));
	}
	std::expected<void, CString> Diff(const CTGitPath& a, const CTGitPath& b, const CString& newer, const CString& older, bool mustExist = true)
	{
		return CGitDiff::Diff(nullptr, &a, &b, newer, older, false, false, 42, true, mustExist, ui);
	}
	void CheckDiff(const std::string& oldContent, const std::string& newContent, const CGitHash& oldRev, const CGitHash& newRev)
	{
		ASSERT_EQ(1U, ui.diffs.size());
		const auto& r = ui.diffs.front();
		EXPECT_EQ(oldRev, r.oldFile.hash);
		EXPECT_EQ(newRev, r.newFile.hash);
		CheckContent(r.oldFile.filename, oldContent);
		CheckContent(r.newFile.filename, newContent);
	}
	void CheckTitles(const CString& oldTitle, const CString& newTitle)
	{
		ASSERT_FALSE(ui.diffs.empty());
		EXPECT_STREQ(oldTitle, ui.diffs.back().oldFile.title);
		EXPECT_STREQ(newTitle, ui.diffs.back().newFile.title);
	}
	CString Title(const CString& name, const CGitHash& hash) const
	{
		return name + L": " + hash.ToString(g_Git.GetShortHASHLength());
	}
};

class GitDiffSHA256Fixture : public GitDiffFixture
{
protected:
	GIT_HASH_TYPE GetHashType() const override
	{
		return GIT_HASH_TYPE::GIT_HASH_SHA256;
	}
};

INSTANTIATE_TEST_SUITE_P(GitDiff, GitDiffFixture, testing::Values(LIBGIT2), GitBackendName);
INSTANTIATE_TEST_SUITE_P(GitDiff, GitDiffSHA256Fixture, testing::Values(LIBGIT2), GitBackendName);

TEST(GitDiff, DefaultUIIsForbidden)
{
	EXPECT_THROW(GetDefaultGitDiffUI(), std::logic_error);
}

void GitDiffFixture::TestTwoCommits()
{
	CTGitPath path(L"file.txt");
	ASSERT_EXPECTED_OK(Diff(path, path, L"HEAD", L"HEAD~1"));
	ASSERT_NO_FATAL_FAILURE(CheckDiff("old", "new", oldHash, newHash));
	const auto& r = ui.diffs.front();
	EXPECT_TRUE(r.alternativeTool);
	EXPECT_EQ(42, r.jumpToLine);
	EXPECT_STREQ(L"file.txt: " + oldHash.ToString(g_Git.GetShortHASHLength()), r.oldFile.title);
	EXPECT_STREQ(L"file.txt: " + newHash.ToString(g_Git.GetShortHASHLength()), r.newFile.title);
	EXPECT_STREQ(g_Git.CombinePath(path), r.oldFile.path);
	EXPECT_STREQ(g_Git.CombinePath(path), r.newFile.path);
	CheckReadOnly(r.oldFile.filename);
	CheckReadOnly(r.newFile.filename);
}

TEST_P(GitDiffFixture, TwoCommits)
{
	TestTwoCommits();
}

TEST_P(GitDiffSHA256Fixture, TwoCommits)
{
	TestTwoCommits();
}

TEST_P(GitDiffFixture, IdenticalCommits)
{
	CTGitPath path(L"file.txt");
	ASSERT_EXPECTED_OK(Diff(path, path, L"HEAD", L"HEAD"));
	CheckDiff("new", "new", newHash, newHash);
	CheckTitles(Title(L"file.txt", newHash), Title(L"file.txt", newHash));
}

TEST_P(GitDiffFixture, AnnotatedTag)
{
	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe -c user.name=Dummy -c user.email=dummy@example.com tag -a -m test old-tag HEAD~1");
	CTGitPath path(L"file.txt");
	ASSERT_EXPECTED_OK(Diff(path, path, L"HEAD", L"old-tag"));
	CheckDiff("old", "new", oldHash, newHash);
	CheckTitles(Title(L"file.txt", oldHash), Title(L"file.txt", newHash));
}

void GitDiffFixture::TestWorkingCopyBothDirections()
{
	ASSERT_NO_FATAL_FAILURE(Write(L"file.txt", "working"));
	CTGitPath path(L"file.txt");
	const auto wc = GitRev::GetWorkingCopyRef(g_Git.GetCurrentRepoHashType());
	ASSERT_EXPECTED_OK(Diff(path, path, wc, L"HEAD"));
	CheckDiff("new", "working", newHash, CGitHash(GetHashType()));
	CheckTitles(Title(L"file.txt", newHash), L"file.txt: Working Tree");
	ui.diffs.clear();
	ASSERT_EXPECTED_OK(Diff(path, path, L"HEAD", wc));
	CheckDiff("working", "new", CGitHash(GetHashType()), newHash);
	CheckTitles(L"file.txt: Working Tree", Title(L"file.txt", newHash));
}

TEST_P(GitDiffFixture, WorkingCopyBothDirections)
{
	TestWorkingCopyBothDirections();
}

TEST_P(GitDiffSHA256Fixture, WorkingCopyBothDirections)
{
	TestWorkingCopyBothDirections();
}

TEST_P(GitDiffFixture, AbsoluteWorkingCopy)
{
	CTGitPath relative(L"file.txt"), absolute(m_Dir.GetTempDir() + L"\\file.txt");
	ASSERT_EXPECTED_OK(Diff(absolute, relative, GitRev::GetWorkingCopyRef(g_Git.GetCurrentRepoHashType()), L"HEAD"));
	ASSERT_NO_FATAL_FAILURE(CheckDiff("new", "new", newHash, CGitHash()));
	CheckTitles(Title(L"file.txt", newHash), absolute.GetWinPathString());
	ui.diffs.clear();
	ASSERT_EXPECTED_OK(Diff(relative, absolute, L"HEAD", GitRev::GetWorkingCopyRef(g_Git.GetCurrentRepoHashType())));
	ASSERT_NO_FATAL_FAILURE(CheckDiff("new", "new", CGitHash(), newHash));
	CheckTitles(absolute.GetWinPathString(), Title(L"file.txt", newHash));
}

TEST_P(GitDiffFixture, RenamedFileWithExplicitOldPath)
{
	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe mv file.txt renamed.txt");
	ASSERT_NO_FATAL_FAILURE(Commit(L"rename"));
	CGitHash renamed;
	ASSERT_EQ(0, m_Git.GetHash(renamed, L"HEAD"));
	CTGitPath newer(L"renamed.txt"), older(L"file.txt");
	ASSERT_EXPECTED_OK(Diff(newer, older, L"HEAD", L"HEAD~1"));
	CheckDiff("new", "new", newHash, renamed);
	CheckTitles(Title(L"file.txt", newHash), Title(L"renamed.txt", renamed));
}

TEST_P(GitDiffFixture, RenamedFileWithImplicitOldPath)
{
	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe mv file.txt renamed.txt");
	ASSERT_NO_FATAL_FAILURE(Commit(L"rename"));
	CGitHash renamed;
	ASSERT_EQ(0, m_Git.GetHash(renamed, L"HEAD"));
	CTGitPath current(L"renamed.txt"), replaced;
	CString oldName = L"file.txt";
	replaced.SetFromGit(L"renamed.txt", &oldName, nullptr);
	replaced.m_Action = CTGitPath::LOGACTIONS_REPLACED;
	// without the replaced action the file does not exist in the older commit
	EXPECT_EXPECTED_FAIL(Diff(current, current, L"HEAD", L"HEAD~1"));
	ASSERT_TRUE(ui.diffs.empty());
	ASSERT_EXPECTED_OK(Diff(current, replaced, L"HEAD", L"HEAD~1"));
	ASSERT_NO_FATAL_FAILURE(CheckDiff("new", "new", newHash, renamed));
	CheckTitles(Title(L"file.txt", newHash), Title(L"renamed.txt", renamed));
}

TEST_P(GitDiffFixture, InvalidRevisions)
{
	CTGitPath path(L"file.txt");
	for (const bool first : { false, true })
	{
		SCOPED_TRACE("first=" + std::to_string(first));
		auto result = Diff(path, path, first ? L"no-such-ref" : L"HEAD", first ? L"HEAD" : L"no-such-ref");
		EXPECT_EXPECTED_FAIL(result);
		EXPECT_TRUE(ui.diffs.empty());
	}
}

TEST_P(GitDiffFixture, MissingCommittedFile)
{
	CTGitPath path(L"file.txt"), missing(L"missing.txt");
	EXPECT_EXPECTED_FAIL(Diff(missing, path, L"HEAD", L"HEAD"));
	EXPECT_EXPECTED_FAIL(Diff(path, missing, L"HEAD", L"HEAD"));
	EXPECT_TRUE(ui.diffs.empty());
}

TEST_P(GitDiffFixture, MissingWorkingCopy)
{
	CTGitPath path(L"file.txt"), missing(L"missing.txt");
	const auto wc = GitRev::GetWorkingCopyRef(g_Git.GetCurrentRepoHashType());
	ui.confirmMissing = true;
	EXPECT_EXPECTED_OK(Diff(missing, path, wc, L"HEAD"));
	EXPECT_EQ(1, ui.missingCalls);
	EXPECT_STREQ(g_Git.CombinePath(missing), ui.missingFilename);
	EXPECT_EQ(0, ui.selectCalls);
	EXPECT_TRUE(ui.diffs.empty());
	ui.confirmMissing = false;
	EXPECT_EXPECTED_OK(Diff(missing, path, wc, L"HEAD"));
	EXPECT_EQ(1, ui.selectCalls);
	EXPECT_TRUE(ui.diffs.empty());
	ui.selectOK = true;
	ui.selected = m_Dir.GetTempDir() + L"\\file.txt";
	ASSERT_EXPECTED_OK(Diff(missing, path, wc, L"HEAD"));
	ASSERT_NO_FATAL_FAILURE(CheckDiff("new", "new", newHash, CGitHash()));
	CheckTitles(Title(L"file.txt", newHash), ui.selected);
}

void GitDiffFixture::TestDiffNullCommittedAndWorkingCopy()
{
	CTGitPath path(L"file.txt");
	for (const bool working : { false, true })
	{
		for (const bool add : { false, true })
		{
			SCOPED_TRACE("working=" + std::to_string(working) + ", add=" + std::to_string(add));
			ui.diffs.clear();
			const auto rev = working ? GitRev::GetWorkingCopyRef(g_Git.GetCurrentRepoHashType()) : L"HEAD";
			const auto hash = working ? CGitHash(GetHashType()) : newHash;
			ASSERT_EXPECTED_OK(CGitDiff::DiffNull(nullptr, &path, rev, add, 17, false, ui));
			ASSERT_NO_FATAL_FAILURE(CheckDiff(add ? "" : "new", add ? "new" : "", add ? CGitHash(GetHashType()) : hash, add ? hash : CGitHash(GetHashType())));
			EXPECT_EQ(17, ui.diffs.front().jumpToLine);
			EXPECT_FALSE(ui.diffs.front().alternativeTool);
		}
	}
}

TEST_P(GitDiffFixture, DiffNullCommittedAndWorkingCopy)
{
	TestDiffNullCommittedAndWorkingCopy();
}

TEST_P(GitDiffSHA256Fixture, DiffNullCommittedAndWorkingCopy)
{
	TestDiffNullCommittedAndWorkingCopy();
}

TEST_P(GitDiffFixture, DiffNullErrors)
{
	CTGitPath path(L"file.txt"), missing(L"missing.txt");
	EXPECT_EXPECTED_FAIL(CGitDiff::DiffNull(nullptr, &path, L"no-such-ref", true, 0, false, ui));
	EXPECT_EXPECTED_FAIL(CGitDiff::DiffNull(nullptr, &missing, L"HEAD", true, 0, false, ui));
	EXPECT_TRUE(ui.diffs.empty());
}

void GitDiffFixture::TestDiffCommitOverloads()
{
	CTGitPath empty, file(L"file.txt");
	ASSERT_TRUE(::CreateDirectory(m_Dir.GetTempDir() + L"\\folder", nullptr));
	CTGitPath folder(L"folder");
	GitRev newer, older;
	newer.m_CommitHash = newHash;
	older.m_CommitHash = oldHash;
	for (const auto* path : { &empty, &folder, &file })
	{
		for (const bool objects : { false, true })
		{
			SCOPED_TRACE(std::string("path=") + (path == &empty ? "empty" : path == &folder ? "folder" : "file") + "; objects=" + std::to_string(objects));
			ui.commits.clear(); ui.diffs.clear();
			ASSERT_EXPECTED_OK(objects ? CGitDiff::DiffCommit(nullptr, *path, *path, &newer, &older, true, ui)
				: CGitDiff::DiffCommit(nullptr, *path, *path, newHash.ToString(), oldHash.ToString(), true, ui));
			if (path == &file)
			{
				CheckDiff("old", "new", oldHash, newHash);
				CheckTitles(Title(L"file.txt", oldHash), Title(L"file.txt", newHash));
				EXPECT_TRUE(ui.commits.empty());
			}
			else
			{
				ASSERT_EQ(1U, ui.commits.size());
				EXPECT_EQ(path != &empty, ui.commits.front().hasPath);
				EXPECT_STREQ(path->GetGitPathString(), ui.commits.front().path);
				EXPECT_STREQ(oldHash.ToString(), ui.commits.front().oldRev);
				EXPECT_STREQ(newHash.ToString(), ui.commits.front().newRev);
				EXPECT_TRUE(ui.diffs.empty());
			}
		}
	}
}

TEST_P(GitDiffFixture, DiffCommitOverloads)
{
	TestDiffCommitOverloads();
}

TEST_P(GitDiffSHA256Fixture, DiffCommitOverloads)
{
	TestDiffCommitOverloads();
}

void GitDiffFixture::TestSubmoduleChangeTypes()
{
	// create unrelated commits with controlled committer dates.
	CString tree;
	ASSERT_EQ(0, m_Git.Run(L"git.exe rev-parse HEAD^{tree}", &tree, CP_UTF8));
	tree.Trim();

	static constexpr struct
	{
		const wchar_t* date;
		const wchar_t* timestamp;
	} dates[] = {
		{ L"2000-01-01T00:00:00+00:00", L"946684800" },
		{ L"2000-01-02T00:00:00+00:00", L"946771200" },
		{ L"2000-01-02T00:00:00+00:00", L"946771200" },
	};
	CGitHash divergent[std::size(dates)];
	for (size_t i = 0; i < std::size(dates); ++i)
	{
		SCOPED_TRACE("i=" + std::to_string(i));

		const auto& [date, timestamp] = dates[i];

		m_Git.m_Environment.SetEnv(L"GIT_AUTHOR_DATE", date);
		m_Git.m_Environment.SetEnv(L"GIT_COMMITTER_DATE", date);
		SCOPE_EXIT
		{
			m_Git.m_Environment.SetEnv(L"GIT_AUTHOR_DATE", nullptr);
			m_Git.m_Environment.SetEnv(L"GIT_COMMITTER_DATE", nullptr);
		};

		CString out;
		ASSERT_GIT_RUN_OK(m_Git, L"git.exe -c user.name=Dummy -c user.email=dummy@example.com commit-tree " + CGit::QuoteParameter(tree) + L" -m divergent" + std::to_wstring(i).c_str(), &out);
		divergent[i] = CGitHash::FromHexStr(out.Trim(), m_Git.GetCurrentRepoHashType());
		ASSERT_FALSE(divergent[i].IsEmpty());

		CString actualTime;
		ASSERT_GIT_RUN_OK(m_Git, L"git.exe log -1 --format=%ct " + divergent[i].ToString() + L" --", &actualTime);
		ASSERT_STREQ(timestamp, actualTime.Trim());
	}
	ASSERT_NE(divergent[0], divergent[1]);
	ASSERT_NE(divergent[1], divergent[2]);

	const CString missingHex(L'1', oldHash.ToString().GetLength());
	const auto missing = CGitHash::FromHexStr(missingHex, m_Git.GetCurrentRepoHashType());
	ASSERT_FALSE(missing.IsEmpty());
	CString missingOutput;
	ASSERT_NE(0, m_Git.Run(L"git.exe cat-file -e " + missing.ToString(), nullptr, CP_UTF8));
	struct Case { CGitHash oldRev, newRev; CGitDiff::ChangeType type; bool oldOK, newOK; };
	const Case cases[] = {
		{ {}, oldHash, CGitDiff::ChangeType::NewSubmodule, true, true },
		{ oldHash, {}, CGitDiff::ChangeType::DeleteSubmodule, true, true },
		{ oldHash, oldHash, CGitDiff::ChangeType::Identical, true, true },
		{ oldHash, newHash, CGitDiff::ChangeType::FastForward, true, true },
		{ newHash, oldHash, CGitDiff::ChangeType::Rewind, true, true },
		{ divergent[0], divergent[1], CGitDiff::ChangeType::NewerTime, true, true },
		{ divergent[1], divergent[0], CGitDiff::ChangeType::OlderTime, true, true },
		{ divergent[1], divergent[2], CGitDiff::ChangeType::SameTime, true, true },
		{ missing, newHash, CGitDiff::ChangeType::Unknown, false, true },
		{ oldHash, missing, CGitDiff::ChangeType::Unknown, true, false },
	};
	for (size_t i = 0; i < std::size(cases); ++i)
	{
		SCOPED_TRACE("i=" + std::to_string(i));
		const auto& c = cases[i];
		bool oldOK = false, newOK = false;
		CGitDiff::ChangeType type = CGitDiff::ChangeType::Unknown;
		CString oldSubject, newSubject;
		CGitDiff::GetSubmoduleChangeType(m_Git, c.oldRev, c.newRev, oldOK, newOK, type, oldSubject, newSubject);
		EXPECT_EQ(std::to_underlying(c.type), std::to_underlying(type));
		EXPECT_EQ(c.oldOK, oldOK);
		EXPECT_EQ(c.newOK, newOK);
		if (c.oldRev == oldHash)
			EXPECT_STREQ(L"old", oldSubject);
		if (c.newRev == newHash)
			EXPECT_STREQ(L"new", newSubject);
	}
}

TEST_P(GitDiffFixture, SubmoduleChangeTypes)
{
	TestSubmoduleChangeTypes();
}

TEST_P(GitDiffSHA256Fixture, SubmoduleChangeTypes)
{
	TestSubmoduleChangeTypes();
}

TEST_P(GitDiffFixture, LaunchFailureIsNotAnError)
{
	ui.launchOK = false;
	CTGitPath path(L"file.txt");
	EXPECT_EXPECTED_OK(Diff(path, path, L"HEAD", L"HEAD~1"));
	EXPECT_EQ(1U, ui.diffs.size());
}

TEST_P(GitDiffFixture, DiffCommitWithRevObjectsError)
{
	CTGitPath missing(L"missing.txt");
	GitRev newer, older;
	newer.m_CommitHash = newHash;
	older.m_CommitHash = oldHash;
	EXPECT_EXPECTED_FAIL(CGitDiff::DiffCommit(nullptr, missing, missing, &newer, &older, false, ui));
	EXPECT_TRUE(ui.diffs.empty());
	EXPECT_TRUE(ui.commits.empty());
}

TEST_P(GitDiffFixture, DiffNullTitles)
{
	CTGitPath path(L"file.txt");
	for (const bool working : { false, true })
	{
		for (const bool add : { false, true })
		{
			SCOPED_TRACE("working=" + std::to_string(working) + ", add=" + std::to_string(add));
			ui.diffs.clear();
			const auto rev = working ? GitRev::GetWorkingCopyRef(g_Git.GetCurrentRepoHashType()) : L"HEAD";
			ASSERT_EXPECTED_OK(CGitDiff::DiffNull(nullptr, &path, rev, add, 0, false, ui));
			ASSERT_EQ(1U, ui.diffs.size());
			const auto& r = ui.diffs.front();
			const auto& empty = add ? r.oldFile : r.newFile;
			const auto& content = add ? r.newFile : r.oldFile;
			EXPECT_STREQ(L"file.txt", empty.title);
			EXPECT_STREQ(Title(L"file.txt", working ? CGitHash() : newHash), content.title);
			EXPECT_STREQ(g_Git.CombinePath(path), empty.path);
			EXPECT_STREQ(g_Git.CombinePath(path), content.path);
		}
	}
}

TEST_P(GitDiffFixture, TwoFilesFromWorkingCopy)
{
	CTGitPath path(L"file.txt");
	const auto wc = GitRev::GetWorkingCopyRef(g_Git.GetCurrentRepoHashType());
	ASSERT_EXPECTED_OK(Diff(path, path, wc, wc));
	ASSERT_EQ(1U, ui.diffs.size());
	EXPECT_STREQ(L"file.txt: Working Tree", ui.diffs.front().oldFile.title);
	EXPECT_STREQ(L"file.txt: Working Tree", ui.diffs.front().newFile.title);
	EXPECT_STREQ(g_Git.CombinePath(path), ui.diffs.front().oldFile.path);
	EXPECT_STREQ(g_Git.CombinePath(path), ui.diffs.front().newFile.path);
}

TEST_P(GitDiffFixture, OptionalCommittedFile)
{
	CTGitPath path(L"file.txt"), missing(L"missing.txt");
	ASSERT_EXPECTED_OK(Diff(missing, path, L"HEAD", L"HEAD", false));
	ASSERT_EQ(1U, ui.diffs.size());
	CheckContent(ui.diffs.front().oldFile.filename, "new");
	CheckTitles(Title(L"file.txt", newHash), Title(L"missing.txt", newHash));
	ui.diffs.clear();
	ASSERT_EXPECTED_OK(Diff(path, missing, L"HEAD", L"HEAD", false));
	ASSERT_EQ(1U, ui.diffs.size());
	CheckContent(ui.diffs.front().newFile.filename, "new");
	CheckTitles(Title(L"missing.txt", newHash), Title(L"file.txt", newHash));
}

TEST_P(GitDiffFixture, DiffCommitError)
{
	CTGitPath path(L"file.txt");
	EXPECT_EXPECTED_FAIL(CGitDiff::DiffCommit(nullptr, path, path, CString(L"no-such-ref"), CString(L"HEAD"), false, ui));
	EXPECT_TRUE(ui.diffs.empty());
	EXPECT_TRUE(ui.commits.empty());
}

class GitDiffSubmoduleFixture : public GitDiffFixture
{
protected:
	void TestCommittedSubmoduleAndRefresh();
	void TestWorkingCopyAndDirty();
	void TestSubmoduleNull();

	CGitHash beforeAdd, afterAdd, afterUpdate, subOld, subNew;
	CString subDir;
	void SetUp() override
	{
		GitDiffFixture::SetUp();
		if (HasFatalFailure()) return;
		beforeAdd = newHash;
		// A local nested repository is sufficient: git add records a gitlink.
		subDir = m_Dir.GetTempDir() + L"\\sub";
		ASSERT_TRUE(::CreateDirectory(subDir, nullptr));
		CGit sub;
		sub.m_CurrentDir = subDir;
		sub.m_IsUseGitDLL = false;
		// The superproject and its gitlinks must use the same object format.
		ASSERT_GIT_RUN_OK_EMPTY(sub, GetInitCommand());
		ASSERT_NO_FATAL_FAILURE(Write(L"sub\\data.txt", "one"));
		ASSERT_GIT_RUN_OK_EMPTY(sub, L"git.exe add data.txt");
		ASSERT_GIT_RUN_OK_EMPTY(sub, L"git.exe -c user.name=Dummy -c user.email=dummy@example.com commit -q -m one");
		ASSERT_EQ(0, sub.GetHash(subOld, L"HEAD"));
		EXPECT_GIT_RUN_OK_NO_OUTPUTCHECK(m_Git, L"git.exe add sub");
		ASSERT_NO_FATAL_FAILURE(Commit(L"add-sub"));
		ASSERT_EQ(0, m_Git.GetHash(afterAdd, L"HEAD"));
		ASSERT_NO_FATAL_FAILURE(Write(L"sub\\data.txt", "two"));
		ASSERT_GIT_RUN_OK_EMPTY(sub, L"git.exe add data.txt");
		ASSERT_GIT_RUN_OK_EMPTY(sub, L"git.exe -c user.name=Dummy -c user.email=dummy@example.com commit -q -m two");
		ASSERT_EQ(0, sub.GetHash(subNew, L"HEAD"));
		ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe add sub");
		ASSERT_NO_FATAL_FAILURE(Commit(L"update-sub"));
		ASSERT_EQ(0, m_Git.GetHash(afterUpdate, L"HEAD"));
	}
	void CheckSubmodule(const CGitHash& oldRev, const CGitHash& newRev, CGitDiff::ChangeType type, bool working, bool dirty)
	{
		ASSERT_FALSE(ui.submodules.empty());
		const auto& r = ui.submodules.back();
		EXPECT_EQ(oldRev, r.oldHash);
		EXPECT_EQ(newRev, r.newHash);
		EXPECT_EQ(type, r.changeType);
		EXPECT_EQ(working, r.workingCopy);
		EXPECT_EQ(dirty, r.dirty);
		EXPECT_STREQ(L"sub", r.path);
		EXPECT_TRUE(ui.diffs.empty());
	}
};
INSTANTIATE_TEST_SUITE_P(GitDiff, GitDiffSubmoduleFixture, testing::Values(LIBGIT2), GitBackendName);

class GitDiffSubmoduleSHA256Fixture : public GitDiffSubmoduleFixture
{
protected:
	GIT_HASH_TYPE GetHashType() const override
	{
		return GIT_HASH_TYPE::GIT_HASH_SHA256;
	}
};

INSTANTIATE_TEST_SUITE_P(GitDiff, GitDiffSubmoduleSHA256Fixture, testing::Values(GIT_CLI), GitBackendName);

void GitDiffSubmoduleFixture::TestCommittedSubmoduleAndRefresh()
{
	CTGitPath path(L"sub");
	ASSERT_TRUE(path.IsDirectory());
	ui.refreshes = 1;
	ASSERT_EXPECTED_OK(Diff(path, path, afterUpdate.ToString(), afterAdd.ToString()));
	ASSERT_EQ(2U, ui.submodules.size());
	CheckSubmodule(subOld, subNew, CGitDiff::ChangeType::FastForward, false, false);
	EXPECT_STREQ(L"one", ui.submodules.back().oldSubject);
	EXPECT_STREQ(L"two", ui.submodules.back().newSubject);
	EXPECT_TRUE(ui.submodules.back().oldOK);
	EXPECT_TRUE(ui.submodules.back().newOK);
}

TEST_P(GitDiffSubmoduleFixture, CommittedSubmoduleAndRefresh)
{
	TestCommittedSubmoduleAndRefresh();
}

TEST_P(GitDiffSubmoduleSHA256Fixture, CommittedSubmoduleAndRefresh)
{
	TestCommittedSubmoduleAndRefresh();
}

void GitDiffSubmoduleFixture::TestWorkingCopyAndDirty()
{
	CTGitPath path(L"sub");
	ASSERT_EXPECTED_OK(Diff(path, path, GitRev::GetWorkingCopyRef(g_Git.GetCurrentRepoHashType()), afterAdd.ToString()));
	CheckSubmodule(subOld, subNew, CGitDiff::ChangeType::FastForward, true, false);
	ui.submodules.clear();
	ASSERT_NO_FATAL_FAILURE(Write(L"sub\\data.txt", "dirty"));
	ASSERT_EXPECTED_OK(Diff(path, path, GitRev::GetWorkingCopyRef(g_Git.GetCurrentRepoHashType()), afterUpdate.ToString()));
	CheckSubmodule(subNew, subNew, CGitDiff::ChangeType::Identical, true, true);
}

TEST_P(GitDiffSubmoduleFixture, WorkingCopyAndDirty)
{
	TestWorkingCopyAndDirty();
}

TEST_P(GitDiffSubmoduleSHA256Fixture, WorkingCopyAndDirty)
{
	TestWorkingCopyAndDirty();
}

TEST_P(GitDiffSubmoduleFixture, UnchangedSubmodule)
{
	CTGitPath path(L"sub");
	EXPECT_EXPECTED_FAIL(Diff(path, path, GitRev::GetWorkingCopyRef(g_Git.GetCurrentRepoHashType()), afterUpdate.ToString()));
	EXPECT_EXPECTED_FAIL(Diff(path, path, afterUpdate.ToString(), afterUpdate.ToString()));
	EXPECT_TRUE(ui.submodules.empty());
}

void GitDiffSubmoduleFixture::TestSubmoduleNull()
{
	CTGitPath path(L"sub");
	using Type = CGitDiff::ChangeType;
	ui.refreshes = 1;
	ASSERT_EXPECTED_OK(CGitDiff::DiffNull(nullptr, &path, afterAdd.ToString(), true, 0, false, ui));
	ASSERT_EQ(2U, ui.submodules.size());
	CheckSubmodule({ g_Git.GetCurrentRepoHashType() }, subOld, Type::NewSubmodule, false, false);
	ui.submodules.clear();
	path.m_Action = CTGitPath::LOGACTIONS_DELETED;
	const auto deleted = CGitDiff::SubmoduleDiffNull(nullptr, &path, afterAdd, ui);
	ASSERT_EXPECTED_OK(deleted);
	EXPECT_FALSE(*deleted);
	CheckSubmodule(subOld, { g_Git.GetCurrentRepoHashType() }, Type::DeleteSubmodule, false, false);
	ui.submodules.clear();
	path.m_Action = {};
	ASSERT_NO_FATAL_FAILURE(Write(L"sub\\data.txt", "dirty"));
	ASSERT_EXPECTED_OK(CGitDiff::SubmoduleDiffNull(nullptr, &path, CGitHash(g_Git.GetCurrentRepoHashType()), ui));
	CheckSubmodule({ g_Git.GetCurrentRepoHashType() }, subNew, Type::NewSubmodule, false, true);
}

TEST_P(GitDiffSubmoduleFixture, SubmoduleNull)
{
	TestSubmoduleNull();
}

TEST_P(GitDiffSubmoduleSHA256Fixture, SubmoduleNull)
{
	TestSubmoduleNull();
}

TEST_P(GitDiffSubmoduleFixture, MissingSubmoduleEntry)
{
	CTGitPath path(L"sub"), missing(L"missing");
	ASSERT_EXPECTED_FAIL(CGitDiff::SubmoduleDiffNull(nullptr, &path, beforeAdd, ui)); // ls-tree output format error
	ASSERT_EXPECTED_FAIL(CGitDiff::SubmoduleDiffNull(nullptr, &missing, CGitHash(), ui)); // ls-files output format error
	EXPECT_TRUE(ui.submodules.empty());
}

TEST_P(GitDiffSubmoduleFixture, WorkingCopyMatchesHeadButNotIndex)
{
	CTGitPath path(L"sub");
	ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe update-index --cacheinfo 160000," + subOld.ToString() + L",sub");
	for (const bool confirm : { false, true })
	{
		SCOPED_TRACE("confirm=" + std::to_string(confirm));
		ui.updated.Empty();
		ui.updateQuestions = 0;
		ui.confirmUpdate = confirm;
		EXPECT_EXPECTED_OK(Diff(path, path, GitRev::GetWorkingCopyRef(g_Git.GetCurrentRepoHashType()), afterUpdate.ToString()));
		EXPECT_EQ(1, ui.updateQuestions);
		EXPECT_STREQ(confirm ? m_Git.m_CurrentDir : CString(), ui.updated);
		EXPECT_TRUE(ui.submodules.empty());
		EXPECT_TRUE(ui.diffs.empty());
	}
}

TEST_P(GitDiffSubmoduleFixture, SubmoduleWithoutRepository)
{
	CTGitPath path(L"sub");
	ASSERT_TRUE(::MoveFile(subDir + L"\\.git", subDir + L"\\.git-moved"));
	ASSERT_EXPECTED_OK(Diff(path, path, afterUpdate.ToString(), afterAdd.ToString()));
	CheckSubmodule(subOld, subNew, CGitDiff::ChangeType::Unknown, false, false);
	EXPECT_FALSE(ui.submodules.back().oldOK);
	EXPECT_FALSE(ui.submodules.back().newOK);
}

TEST_P(GitDiffSubmoduleFixture, DiffNullSubmoduleError)
{
	CTGitPath missing(L"missing");
	ASSERT_TRUE(::CreateDirectory(m_Dir.GetTempDir() + L"\\missing", nullptr));
	ASSERT_TRUE(missing.IsDirectory());
	EXPECT_EXPECTED_FAIL(CGitDiff::DiffNull(nullptr, &missing, L"HEAD", true, 0, false, ui)); // ls-tree output format error
	EXPECT_TRUE(ui.submodules.empty());
}
