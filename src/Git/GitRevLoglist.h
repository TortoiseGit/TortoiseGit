// TortoiseGit - a Windows shell extension for easy version control

// Copyright (C) 2008-2026 - TortoiseGit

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
#include "GitRev.h"
#include "TGitPath.h"
#include "gitdll.h"
#include "lanes.h"

class CGit;
extern CGit g_Git;
class GitRevLoglist;
class CLogCache;
class IAsyncDiffCB;

using CALL_UPDATE_DIFF_ASYNC = void(GitRevLoglist* pRev, IAsyncDiffCB* data);

class GitRevLoglist : public GitRev
{
public:
	friend class CLogCache;

	GitRevLoglist();
	~GitRevLoglist();

	class GitRevLoglistSharedFiles
	{
	public:
		GitRevLoglistSharedFiles(PSRWLOCK lock, const CTGitPathList& files)
			: m_lock(lock)
			, m_files(files)
		{
			AcquireSRWLockShared(m_lock);
		}

		~GitRevLoglistSharedFiles() { ReleaseSRWLockShared(m_lock); }

		inline int GetCount() const { return m_files.GetCount(); }
		inline const CTGitPath& operator[](INT_PTR index) const { return m_files[index]; }

		const CTGitPathList& m_files;

	private:
		PSRWLOCK m_lock;
	};

	class GitRevLoglistSharedFilesWriter
	{
	public:
		GitRevLoglistSharedFilesWriter(PSRWLOCK lock, CTGitPathList& files, CTGitPathList& unrevfiles)
			: m_lock(lock)
			, m_files(files)
			, m_UnRevFiles(unrevfiles)
		{
			AcquireSRWLockExclusive(m_lock);
		}

		~GitRevLoglistSharedFilesWriter() { ReleaseSRWLockExclusive(m_lock); }

		CTGitPathList& m_files;
		CTGitPathList& m_UnRevFiles;

	private:
		PSRWLOCK m_lock;
	};

protected:
	int				m_RebaseAction = 0;
	unsigned int	m_Action = 0;
	CTGitPathList	m_Files;
	CTGitPathList	m_UnRevFiles;

	SRWLOCK m_lock;

public:
	CString m_Notes;

	wchar_t m_Mark = '\0';
	bool m_RolledUp = false; // Parent commits up to the next merge, fork or ref are not shown
	bool m_RolledUpIsForced = false; // for CGitLogList::ContextMenuAction()/ID_TOGGLE_ROLLUP
	CString m_Ref; // for Refloglist
	CString m_RefAction; // for Refloglist

	// Show version tree Graphic
	std::vector<Lanes::LaneType> m_Lanes;

	static std::atomic<std::shared_ptr<CGitMailmap>> s_Mailmap;

	volatile LONG m_IsDiffFiles = FALSE;
	bool m_HasMissingBlobs = false; // in a partial clone, so some line counts are unknown and must not be cached

	CALL_UPDATE_DIFF_ASYNC* m_CallDiffAsync = nullptr;

	int CheckAndDiff()
	{
		if (!m_IsDiffFiles && !m_CommitHash.IsEmpty())
		{
			int ret = 0;
			ret = SafeFetchFullInfo(&g_Git);
			if (ret != 0)
				InterlockedExchange(&m_IsDiffFiles, 2);
			else
				InterlockedExchange(&m_IsDiffFiles, TRUE);
			return ret;
		}
		return 1;
	}

public:
	unsigned int& GetAction(IAsyncDiffCB* data)
	{
		if (!m_IsDiffFiles && m_CallDiffAsync)
			m_CallDiffAsync(this, data);
		else
			CheckAndDiff();
		return m_Action;
	}

	int& GetRebaseAction()
	{
		return m_RebaseAction;
	}

	GitRevLoglistSharedFiles GetFiles(IAsyncDiffCB* data)
	{
		// data might be nullptr when instant data is requested, cf. CGitLogListAction
		if (data && !m_IsDiffFiles && m_CallDiffAsync)
			m_CallDiffAsync(this, data);
		else
			CheckAndDiff();
		return GitRevLoglistSharedFiles(&m_lock, m_Files);
	}

	GitRevLoglistSharedFilesWriter GetFilesWriter()
	{
		return GitRevLoglistSharedFilesWriter(&m_lock, m_Files, m_UnRevFiles);
	}

	CTGitPathList& GetUnRevFiles()
	{
		return m_UnRevFiles;
	}

	void Parse(GIT_COMMIT* commit, const CGitMailmap* mailmap)
	{
		ParserParentFromCommit(commit);
		ParserFromCommit(commit);
		// no caching here, because mailmap might have changed
		if (mailmap)
			ApplyMailmap(*mailmap);
	}

public:
	CString& GetAuthorName()
	{
		return m_AuthorName;
	}

	CString& GetAuthorEmail()
	{
		return m_AuthorEmail;
	}

	CTime& GetAuthorDate()
	{
		return m_AuthorDate;
	}

	CString& GetCommitterName()
	{
		return m_CommitterName;
	}

	CString& GetCommitterEmail()
	{
		return m_CommitterEmail;
	}

	CTime& GetCommitterDate()
	{
		return m_CommitterDate;
	}

	CString& GetSubject()
	{
		return m_Subject;
	}

	CString& GetBody()
	{
		return m_Body;
	}

	CString GetSubjectBody(bool crlf = false) const
	{
		CString ret(m_Subject);
		if (!crlf)
		{
			ret += L"\n";
			ret += m_Body;
		}
		else
		{
			ret.TrimRight();
			ret += L"\r\n";
			CString body(m_Body);
			body.Replace(L"\n", L"\r\n");
			ret += body.TrimRight();
		}
		return ret;
	}

	BOOL IsBoundary() const { return m_Mark == L'-'; }

	void Clear() override;

	int SafeFetchFullInfo(CGit* git);

	int SafeGetSimpleList(CGit* git);
	volatile LONG m_IsSimpleListReady = FALSE;
	STRING_VECTOR m_SimpleFileList;  /* use for find and filter, no rename detection and line num stat info */

	static int GetRefLog(const CString& ref, std::vector<GitRevLoglist>& refloglist, CString& error);
};
