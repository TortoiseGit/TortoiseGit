// TortoiseGit - a Windows shell extension for easy version control

// Copyright (C) 2015-2018, 2021, 2023, 2026 - TortoiseGit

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
#include "Git.h"
#include "StringUtils.h"
#include "PathUtils.h"
#include "DirFileEnum.h"
#include "gtest_helper.h"

enum config
{
	LIBGIT2_ALL,
	LIBGIT2,
	LIBGIT,
	GIT_CLI,
};

inline constexpr auto GitBackendName = [](const auto& info) -> std::string
{
	switch (info.param)
	{
	case GIT_CLI:		return "GitCLI";
	case LIBGIT:		return "LibGit";
	case LIBGIT2:		return "LibGit2";
	case LIBGIT2_ALL:	return "LibGit2All";
	default:			ATLASSERT(false); return "Unknown";
	}
};

static bool GetResourcesDir(CString& resourcesDir)
{
	resourcesDir = CPathUtils::GetAppDirectory() + L"\\resources";
	if (!PathIsDirectory(resourcesDir))
		resourcesDir = CPathUtils::GetAppDirectory() + L"\\..\\..\\..\\test\\UnitTests\\resources";
	return PathIsDirectory(resourcesDir) != FALSE;
}

static void CopyRecursively(const CString& source, const CString& dest)
{
	CDirFileEnum finder(source);
	while (auto file = finder.NextFile())
	{
		CString filepath = file->GetFilePath();
		CString relpath = filepath.Mid(source.GetLength());
		if (file->IsDirectory())
			EXPECT_TRUE(CreateDirectory(dest + relpath, nullptr));
		else
			EXPECT_TRUE(CopyFile(filepath, dest + relpath, false));
	}
}

class CBasicGitFixture : public ::testing::TestWithParam<config>
{
protected:
	virtual void SetUp() override
	{
		switch (GetParam())
		{
		case LIBGIT2_ALL:
			m_Git.m_IsUseLibGit2 = true;
			m_Git.m_IsUseLibGit2_mask = 0xffffffff;
			m_Git.m_IsUseGitDLL = false;
			break;
		case LIBGIT2:
			m_Git.m_IsUseLibGit2 = true;
			m_Git.m_IsUseLibGit2_mask = DEFAULT_USE_LIBGIT2_MASK;
			m_Git.m_IsUseGitDLL = false;
			break;
		case LIBGIT:
			m_Git.m_IsUseLibGit2 = false;
			m_Git.m_IsUseLibGit2_mask = 0;
			m_Git.m_IsUseGitDLL = true;
			break;
		case GIT_CLI:
			m_Git.m_IsUseLibGit2 = false;
			m_Git.m_IsUseLibGit2_mask = 0;
			m_Git.m_IsUseGitDLL = false;
		}
		m_Git.m_CurrentDir = m_Dir.GetTempDir();
		// some methods rely on g_Git, so set values there as well
		g_Git.m_IsGitDllInited = false;
		g_Git.m_CurrentDir = m_Git.m_CurrentDir;
		g_Git.m_IsUseGitDLL = m_Git.m_IsUseGitDLL;
		g_Git.m_IsUseLibGit2 = m_Git.m_IsUseLibGit2;
		g_Git.m_IsUseLibGit2_mask = m_Git.m_IsUseLibGit2_mask;
		g_Git.m_hashType = m_Git.m_hashType;
		// libgit relies on CWD being set to working tree
		ASSERT_TRUE(::SetCurrentDirectory(m_Git.m_CurrentDir));

		if (CGit::ms_LastMsysGitVersion == 0)
			CGit::ms_LastMsysGitVersion = max(0, m_Git.GetGitVersion(nullptr, nullptr));
	}

	virtual void TearDown() override
	{
		SetCurrentDirectory(CPathUtils::GetAppDirectory());
	}

public:
	CGit m_Git;
	CAutoTempDir m_Dir;
};

class CBasicGitWithTestRepoCreatorFixture : public CBasicGitFixture
{
protected:
	CBasicGitWithTestRepoCreatorFixture(const CString& arepo = L"git-repo1")
	: prefix(L"\\.git")
	, m_reponame(arepo)
	{
	}

	void SetUpTestRepo(CString path)
	{
		CString resourcesDir;
		ASSERT_TRUE(GetResourcesDir(resourcesDir));
		CPathUtils::TrimTrailingPathDelimiter(path);
		::CreateDirectory(path, nullptr);
		ASSERT_TRUE(::PathIsDirectory(path));
		if (!prefix.IsEmpty())
			ASSERT_TRUE(::CreateDirectory(path + prefix, nullptr));
		CString repoDir = resourcesDir + L"\\" + m_reponame;
		ASSERT_NO_FATAL_FAILURE(CopyRecursively(repoDir, path + prefix));
		CString configFile = path + prefix + L"\\config";
		CString text;
		ASSERT_TRUE(CStringUtils::ReadStringFromTextFile(configFile, text));
		text += L"\n[core]\n  autocrlf = false\n[user]\n  name = User\n  email = user@example.com\n";
		ASSERT_TRUE(CStringUtils::WriteStringToTextFile(configFile, text));
	}

	virtual void SetUp() override
	{
		ASSERT_NO_FATAL_FAILURE(CBasicGitFixture::SetUp());
	}

	CString prefix;
private:
	CString m_reponame;
};

class CBasicGitWithTestRepoFixture : public CBasicGitWithTestRepoCreatorFixture
{
protected:
	CBasicGitWithTestRepoFixture() : CBasicGitWithTestRepoCreatorFixture() {};
	CBasicGitWithTestRepoFixture(const CString& arepo) : CBasicGitWithTestRepoCreatorFixture(arepo) {};
	virtual void SetUp() override
	{
		ASSERT_NO_FATAL_FAILURE(CBasicGitWithTestRepoCreatorFixture::SetUp());
		ASSERT_NO_FATAL_FAILURE(SetUpTestRepo(m_Dir.GetTempDir()));
	}
};

class CBasicGitWithTestRepoBareFixture : public CBasicGitWithTestRepoFixture
{
public:
	CBasicGitWithTestRepoBareFixture() : CBasicGitWithTestRepoFixture() {};
	CBasicGitWithTestRepoBareFixture(const CString& arepo) : CBasicGitWithTestRepoFixture(arepo) {};

protected:
	virtual void SetUp() override
	{
		prefix.Empty();
		ASSERT_NO_FATAL_FAILURE(CBasicGitWithTestRepoFixture::SetUp());

		ASSERT_TRUE(::DeleteFile(m_Dir.GetTempDir() + L"\\index"));
		CString configFile = m_Dir.GetTempDir() + L"\\config";
		CString text;
		ASSERT_TRUE(CStringUtils::ReadStringFromTextFile(configFile, text));
		ASSERT_EQ(1, text.Replace(L"bare = false", L"bare = true"));
		ASSERT_TRUE(CStringUtils::WriteStringToTextFile(configFile, text));
	}
};

class CBasicGitWithSubmoduleRepositoryFixture : public CBasicGitWithTestRepoFixture
{
public:
	CBasicGitWithSubmoduleRepositoryFixture() : CBasicGitWithTestRepoFixture(L"git-submodules-repo") {};
};

class CBasicGitWithSubmodulRepoeBareFixture : public CBasicGitWithTestRepoBareFixture
{
public:
	CBasicGitWithSubmodulRepoeBareFixture() : CBasicGitWithTestRepoBareFixture(L"git-submodules-repo") {};
};

class CBasicGitWithEmptyRepositoryFixture : public CBasicGitFixture
{
public:
	CBasicGitWithEmptyRepositoryFixture() = default;
	CBasicGitWithEmptyRepositoryFixture(CString objectFormat)
		: m_objectformat(objectFormat)
	{}

protected:
	CString m_objectformat{"sha1"};

	virtual void SetUp() override
	{
		ASSERT_NO_FATAL_FAILURE(CBasicGitFixture::SetUp());
		ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe init -q -b master --object-format=" + m_objectformat);
		EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe config core.autocrlf false");
		EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe config user.name User");
		EXPECT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe config user.email user@example.com");
	}
};

class CBasicGitWithEmptySHA256RepositoryFixture : public CBasicGitWithEmptyRepositoryFixture
{
public:
	CBasicGitWithEmptySHA256RepositoryFixture() : CBasicGitWithEmptyRepositoryFixture(L"sha256") {};
};

class CBasicGitWithEmptyBareRepositoryFixture : public CBasicGitFixture
{
protected:
	virtual void SetUp() override
	{
		ASSERT_NO_FATAL_FAILURE(CBasicGitFixture::SetUp());
		ASSERT_GIT_RUN_OK_EMPTY(m_Git, L"git.exe init -q --bare -b master --object-format=sha1");
	}
};
