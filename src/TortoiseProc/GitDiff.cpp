// TortoiseGit - a Windows shell extension for easy version control

// Copyright (C) 2003-2008 - TortoiseSVN
// Copyright (C) 2008-2020, 2023, 2025-2026 - TortoiseGit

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

#include "stdafx.h"
#include "GitDiff.h"
#include "GitDiffUI.h"
#include "AppUtils.h"
#include "gittype.h"
#ifndef TGIT_TESTS_ONLY
#include "resource.h"
#endif
#include "TempFile.h"

std::expected<bool, CString> CGitDiff::SubmoduleDiffNull(HWND hWnd, const CTGitPath* pPath, const CGitHash& hash, IGitDiffUI& ui)
{
	CString newsub;
	CGitHash newhash;

	CString cmd;
	try
	{
		if (!hash.IsEmpty())
			cmd.Format(L"git.exe ls-tree %s -- %s", static_cast<LPCWSTR>(hash.ToString()), static_cast<LPCWSTR>(CGit::QuoteParameter(pPath->GetGitPathString())));
		else
			cmd.Format(L"git.exe ls-files -s -- %s", static_cast<LPCWSTR>(CGit::QuoteParameter(pPath->GetGitPathString())));
	}
	catch (illegal_git_parameter& e)
	{
		return std::unexpected(e.cause());
	}

	CString output, err;
	if (g_Git.Run(cmd, &output, &err, CP_UTF8))
		return std::unexpected(output + L'\n' + err);

	int start = output.Find(L' ');
	if(start>0)
	{
		if (!hash.IsEmpty()) // in ls-files the hash is in the second column; in ls-tree it's in the third one
			start = output.Find(L' ', start + 1);
		if(start>0)
			newhash = CGitHash::FromHexStr(output.Mid(start + 1, GIT_HASH_SIZE * 2));

		CGit subgit;
		subgit.m_IsUseGitDLL = false;
		subgit.m_CurrentDir = g_Git.CombinePath(pPath);
		const int encode = CAppUtils::GetLogOutputEncode(&subgit);

		cmd.Format(L"git.exe log -n1 --pretty=format:\"%%s\" %s --", static_cast<LPCWSTR>(newhash.ToString()));
		const bool toOK = !subgit.Run(cmd, &newsub, encode);

		bool dirty = false;
		if (hash.IsEmpty() && !(pPath->m_Action & CTGitPath::LOGACTIONS_DELETED))
		{
			CString dirtyList;
			subgit.Run(L"git.exe status --porcelain", &dirtyList, encode);
			dirty = !dirtyList.IsEmpty();
		}

		if (pPath->m_Action & CTGitPath::LOGACTIONS_DELETED)
			return ui.ShowSubmoduleDiff(hWnd, { pPath->GetWinPathString(), false, newhash, newsub, toOK, CGitHash(), L"", false, dirty, ChangeType::DeleteSubmodule });
		return ui.ShowSubmoduleDiff(hWnd, { pPath->GetWinPathString(), false, CGitHash(), L"", true, newhash, newsub, toOK, dirty, ChangeType::NewSubmodule });
	}

	if (!hash.IsEmpty())
		return std::unexpected(L"ls-tree output format error");
	return std::unexpected(L"ls-files output format error");
}

std::expected<void, CString> CGitDiff::DiffNull(HWND hWnd, const CTGitPath* pPath, const CString& rev1, bool bIsAdd, int jumpToLine, bool bAlternative, bool bFetchInBackground)
{
	return DiffNull(hWnd, pPath, rev1, bIsAdd, jumpToLine, bAlternative, GetDefaultGitDiffUI(), bFetchInBackground);
}

std::expected<void, CString> CGitDiff::DiffNull(HWND hWnd, const CTGitPath* pPath, const CString& rev1, bool bIsAdd, int jumpToLine, bool bAlternative, IGitDiffUI& ui, bool bFetchInBackground)
{
	CGitHash rev1Hash;
	if (rev1 != GitRev::GetWorkingCopyRef())
	{
		if (g_Git.GetHash(rev1Hash, rev1 + L"^{}")) // make sure we have a HASH here, otherwise filenames might be invalid, also add ^{} in order to dereference signed tags
			return std::unexpected(g_Git.GetGitLastErr(L"Could not get hash of \"" + rev1 + L"^{}\"."));
	}
	CString file1;
	CString nullfile;
	CString cmd;

	if(pPath->IsDirectory())
	{
		std::expected<bool, CString> result; // refresh if result = true
		CTGitPath path = *pPath;
		while ((result = SubmoduleDiffNull(hWnd, &path, rev1Hash, ui)).has_value() && result.value())
			path.SetFromGit(pPath->GetGitPathString());
		if (!result.has_value())
			return std::unexpected(result.error());
		return {};
	}

	if (bFetchInBackground && ui.FetchMissingBlobsInBackground(hWnd, { { rev1Hash, *pPath } }, [=, &ui, path = *pPath] { return DiffNull(hWnd, &path, rev1, bIsAdd, jumpToLine, bAlternative, ui); }))
		return {};

	if (!rev1Hash.IsEmpty())
	{
		file1 = CTempFiles::Instance().GetTempFilePath(false, *pPath, rev1Hash).GetWinPathString();
		if (g_Git.GetOneFile(rev1Hash.ToString(), *pPath, file1))
		{
			CString out;
#ifndef TGIT_TESTS_ONLY
			out.FormatMessage(IDS_STATUSLIST_CHECKOUTFILEFAILED, static_cast<LPCWSTR>(pPath->GetGitPathString()), static_cast<LPCWSTR>(rev1Hash.ToString()), static_cast<LPCWSTR>(file1));
#endif
			return std::unexpected(g_Git.GetGitLastErr(out, CGit::GIT_CMD_GETONEFILE));
		}
		::SetFileAttributes(file1, FILE_ATTRIBUTE_READONLY);
	}
	else
		file1 = g_Git.CombinePath(pPath);

	CString tempfile = CTempFiles::Instance().GetTempFilePath(false, *pPath, rev1Hash).GetWinPathString();
	::SetFileAttributes(tempfile, FILE_ATTRIBUTE_READONLY);

	if(bIsAdd)
		ui.LaunchDiff({ { tempfile, pPath->GetGitPathString(), g_Git.CombinePath(pPath), CGitHash() },
						{ file1, pPath->GetGitPathString() + L": " + rev1Hash.ToString(g_Git.GetShortHASHLength()), g_Git.CombinePath(pPath), rev1Hash },
						bAlternative, jumpToLine });
	else
		ui.LaunchDiff({ { file1, pPath->GetGitPathString() + L": " + rev1Hash.ToString(g_Git.GetShortHASHLength()), g_Git.CombinePath(pPath), rev1Hash },
						{ tempfile, pPath->GetGitPathString(), g_Git.CombinePath(pPath), CGitHash() },
						bAlternative, jumpToLine });
	return {};
}

std::expected<bool, CString> CGitDiff::SubmoduleDiff(HWND hWnd, const CTGitPath* pPath, const CTGitPath* /*pPath2*/, const CGitHash& rev1, const CGitHash& rev2, bool /*blame*/, bool /*unified*/, IGitDiffUI& ui)
{
	CGitHash oldhash;
	CGitHash newhash;
	bool dirty = false;

	CString quotedPath;
	try
	{
		quotedPath = CGit::QuoteParameter(pPath->GetGitPathString());
	}
	catch (illegal_git_parameter& e)
	{
		return std::unexpected(e.cause());
	}

	CString cmd;
	bool isWorkingCopy = false;
	if (rev2.IsEmpty() || rev1.IsEmpty())
	{
		CGitHash rev;
		if (!rev2.IsEmpty())
			rev = rev2;
		if (!rev1.IsEmpty())
			rev = rev1;

		isWorkingCopy = true;

		cmd.Format(L"git.exe diff --submodule=short %s -- %s",
		static_cast<LPCWSTR>(rev.ToString()), static_cast<LPCWSTR>(quotedPath));

		CString output, err;
		if (g_Git.Run(cmd, &output, &err, CP_UTF8))
			return std::unexpected(output + L'\n' + err);

		if (output.IsEmpty())
		{
			output.Empty();
			err.Empty();
			// also compare against index
			cmd.Format(L"git.exe diff --submodule=short -- %s", static_cast<LPCWSTR>(quotedPath));
			if (g_Git.Run(cmd, &output, &err, CP_UTF8))
				return std::unexpected(output + L'\n' + err);

			if (output.IsEmpty())
			{
				CString out;
#ifndef TGIT_TESTS_ONLY
				out.LoadString(IDS_ERR_EMPTYDIFF);
#else
				out = L"empty diff";
#endif
				return std::unexpected(out);
			}
			else if (ui.ConfirmSubmoduleUpdate(hWnd))
				ui.UpdateSubmodule(g_Git.m_CurrentDir);
			return false;
		}

		int start =0;
		const int oldstart = output.Find(L"-Subproject commit", start);
		if(oldstart<0)
			return std::unexpected(L"-Subproject Diff Format error");
		oldhash = CGitHash::FromHexStr(output.Mid(oldstart + static_cast<int>(wcslen(L"-Subproject commit")) + 1, GIT_HASH_SIZE * 2));
		start = 0;
		const int newstart = output.Find(L"+Subproject commit", start);
		if (newstart < 0)
			return std::unexpected(L"+Subproject Diff Format error");
		newhash = CGitHash::FromHexStr(output.Mid(newstart + static_cast<int>(wcslen(L"+Subproject commit")) + 1, GIT_HASH_SIZE * 2));
		dirty = output.Mid(newstart + static_cast<int>(wcslen(L"+Subproject commit")) + GIT_HASH_SIZE * 2 + 1) == L"-dirty\n";
	}
	else
	{
		cmd.Format(L"git.exe diff-tree -r -z %s %s -- %s",
		static_cast<LPCWSTR>(rev2.ToString()), static_cast<LPCWSTR>(rev1.ToString()), static_cast<LPCWSTR>(quotedPath));

		BYTE_VECTOR bytes, errBytes;
		if(g_Git.Run(cmd, &bytes, &errBytes))
			return std::unexpected(errBytes);

		if (bytes.size() < strlen(":000000 000000 ") + 2 * GIT_HASH_SIZE + 1 + 2 * GIT_HASH_SIZE)
			return std::unexpected(L"git diff-tree gives invalid output");
		oldhash = CGitHash::FromHexStr(std::string_view(&bytes[strlen(":000000 000000 ")], 2 * GIT_HASH_SIZE));
		newhash = CGitHash::FromHexStr(std::string_view(&bytes[strlen(":000000 000000 ") + 2 * GIT_HASH_SIZE + 1], 2 * GIT_HASH_SIZE));
	}

	CString oldsub;
	CString newsub;
	bool oldOK = false, newOK = false;

	CGit subgit;
	subgit.m_IsUseGitDLL = false;
	subgit.m_CurrentDir = g_Git.CombinePath(pPath);
	ChangeType changeType = ChangeType::Unknown;

	if (CTGitPath(subgit.m_CurrentDir).HasAdminDir())
		GetSubmoduleChangeType(subgit, oldhash, newhash, oldOK, newOK, changeType, oldsub, newsub);

	return ui.ShowSubmoduleDiff(hWnd, { pPath->GetWinPathString(), isWorkingCopy, oldhash, oldsub, oldOK, newhash, newsub, newOK, dirty, changeType });
}

void CGitDiff::GetSubmoduleChangeType(CGit& subgit, const CGitHash& oldhash, const CGitHash& newhash, bool& oldOK, bool& newOK, ChangeType& changeType, CString& oldsub, CString& newsub)
{
	CString cmd;
	const int encode = CAppUtils::GetLogOutputEncode(&subgit);
	int64_t oldTime = 0, newTime = 0;

	if (!oldhash.IsEmpty())
	{
		CString cmdout, cmderr;
		cmd.Format(L"git.exe log -n1 --pretty=format:\"%%ct %%s\" %s --", static_cast<LPCWSTR>(oldhash.ToString()));
		oldOK = !subgit.Run(cmd, &cmdout, &cmderr, encode);
		if (oldOK)
		{
			int pos = cmdout.Find(L' ');
			oldTime = _wtoi64(cmdout.Left(pos));
			oldsub = cmdout.Mid(pos + 1);
		}
		else
			oldsub = cmderr;
	}
	if (!newhash.IsEmpty())
	{
		CString cmdout, cmderr;
		cmd.Format(L"git.exe log -n1 --pretty=format:\"%%ct %%s\" %s --", static_cast<LPCWSTR>(newhash.ToString()));
		newOK = !subgit.Run(cmd, &cmdout, &cmderr, encode);
		if (newOK)
		{
			int pos = cmdout.Find(L' ');
			newTime = _wtoi64(cmdout.Left(pos));
			newsub = cmdout.Mid(pos + 1);
		}
		else
			newsub = cmderr;
	}

	if (oldhash.IsEmpty())
	{
		oldOK = true;
		changeType = ChangeType::NewSubmodule;
	}
	else if (newhash.IsEmpty())
	{
		newOK = true;
		changeType = ChangeType::DeleteSubmodule;
	}
	else if (oldhash != newhash)
	{
		bool ffNewer = subgit.IsFastForward(oldhash.ToString(), newhash.ToString());
		if (!ffNewer)
		{
			bool ffOlder = subgit.IsFastForward(newhash.ToString(), oldhash.ToString());
			if (!ffOlder)
			{
				if (newTime > oldTime)
					changeType = ChangeType::NewerTime;
				else if (newTime < oldTime)
					changeType = ChangeType::OlderTime;
				else
					changeType = ChangeType::SameTime;
			}
			else
				changeType = ChangeType::Rewind;
		}
		else
			changeType = ChangeType::FastForward;
	}
	else if (oldhash == newhash)
		changeType = ChangeType::Identical;

	if (!oldOK || !newOK)
		changeType = ChangeType::Unknown;
}

std::expected<void, CString> CGitDiff::Diff(HWND hWnd, const CTGitPath* pPath, const CTGitPath* pPath2, const CString& rev1, const CString& rev2, bool blame, bool unified, int jumpToLine, bool bAlternativeTool, bool mustExist, bool bFetchInBackground)
{
	return Diff(hWnd, pPath, pPath2, rev1, rev2, blame, unified, jumpToLine, bAlternativeTool, mustExist, GetDefaultGitDiffUI(), bFetchInBackground);
}

std::expected<void, CString> CGitDiff::Diff(HWND hWnd, const CTGitPath* pPath, const CTGitPath* pPath2, const CString& rev1, const CString& rev2, bool /*blame*/, bool /*unified*/, int jumpToLine, bool bAlternativeTool, bool mustExist, IGitDiffUI& ui, bool bFetchInBackground)
{
	// make sure we have HASHes here, otherwise filenames might be invalid
	CGitHash rev1Hash;
	CGitHash rev2Hash;
	if (rev1 != GitRev::GetWorkingCopyRef())
	{
		if (g_Git.GetHash(rev1Hash, rev1 + L"^{}")) // add ^{} in order to dereference signed tags
			return std::unexpected(g_Git.GetGitLastErr(L"Could not get hash of \"" + rev1 + L"^{}\"."));
	}
	if (rev2 != GitRev::GetWorkingCopyRef())
	{
		if (g_Git.GetHash(rev2Hash, rev2 + L"^{}")) // add ^{} in order to dereference signed tags
			return std::unexpected(g_Git.GetGitLastErr(L"Could not get hash of \"" + rev2 + L"^{}\"."));
	}

	CString file1;
	CString title1;
	CString cmd;

	if(pPath->IsDirectory() || pPath2->IsDirectory())
	{
		std::expected<bool, CString> result; // refresh if result = true
		CTGitPath path = *pPath;
		CTGitPath path2 = *pPath2;
		while ((result = SubmoduleDiff(hWnd, &path, &path2, rev1Hash, rev2Hash, false, false, ui)).has_value() && result.value())
		{
			path.SetFromGit(pPath->GetGitPathString());
			path2.SetFromGit(pPath2->GetGitPathString());
		}
		if (!result.has_value())
			return std::unexpected(result.error());
		return {};
	}

	CTGitPath fileName = *pPath2;
	if (pPath2->m_Action & CTGitPath::LOGACTIONS_REPLACED)
		fileName = CTGitPath(pPath2->GetGitOldPathString());

	if (bFetchInBackground && ui.FetchMissingBlobsInBackground(hWnd, { { rev1Hash, *pPath }, { rev2Hash, fileName } }, [=, &ui, path1 = *pPath, path2 = *pPath2] { return Diff(hWnd, &path1, &path2, rev1, rev2, false, false, jumpToLine, bAlternativeTool, mustExist, ui); }))
		return {};

	if (CString error; g_Git.FetchMissingBlobs({ { rev1Hash, *pPath }, { rev2Hash, fileName } }, error))
		return std::unexpected(error);

	if (!rev1Hash.IsEmpty())
	{
		// use original file extension, an external diff tool might need it
		file1 = CTempFiles::Instance().GetTempFilePath(false, *pPath, rev1Hash).GetWinPathString();
		title1 = pPath->GetGitPathString() + L": " + rev1Hash.ToString(g_Git.GetShortHASHLength());
		auto ret = g_Git.GetOneFile(rev1Hash.ToString(), *pPath, file1);
		if (ret && !(!mustExist && ret == GIT_ENOTFOUND))
		{
			CString out;
#ifndef TGIT_TESTS_ONLY
			out.FormatMessage(IDS_STATUSLIST_CHECKOUTFILEFAILED, static_cast<LPCWSTR>(pPath->GetGitPathString()), static_cast<LPCWSTR>(rev1Hash.ToString()), static_cast<LPCWSTR>(file1));
#endif
			return std::unexpected(g_Git.GetGitLastErr(out, CGit::GIT_CMD_GETONEFILE));
		}
		::SetFileAttributes(file1, FILE_ATTRIBUTE_READONLY);
	}
	else
	{
		if (PathIsRelative(pPath->GetWinPath()))
		{
			file1 = g_Git.CombinePath(pPath);
#ifndef TGIT_TESTS_ONLY
			title1.Format(IDS_DIFF_WCNAME, static_cast<LPCWSTR>(pPath->GetGitPathString()));
#else
			title1 = pPath->GetGitPathString() + L": Working Tree";
#endif
		}
		else
		{
			file1 = pPath->GetWinPathString();
			title1 = pPath->GetWinPathString();
		}
		if (!PathFileExists(file1))
		{
			if (ui.ConfirmMissingFile(hWnd, file1))
				return {};
			if (!ui.SelectFile(file1))
				return {};
			title1 = file1;
		}
	}

	CString file2;
	CString title2;
	if (!rev2Hash.IsEmpty())
	{
		file2 = CTempFiles::Instance().GetTempFilePath(false, fileName, rev2Hash).GetWinPathString();
		title2 = fileName.GetGitPathString() + L": " + rev2Hash.ToString(g_Git.GetShortHASHLength());
		const auto ret = g_Git.GetOneFile(rev2Hash.ToString(), fileName, file2);
		if (ret && !(!mustExist && ret == GIT_ENOTFOUND))
		{
			CString out;
#ifndef TGIT_TESTS_ONLY
			out.FormatMessage(IDS_STATUSLIST_CHECKOUTFILEFAILED, static_cast<LPCWSTR>(pPath2->GetGitPathString()), static_cast<LPCWSTR>(rev2Hash.ToString()), static_cast<LPCWSTR>(file2));
#endif
			return std::unexpected(g_Git.GetGitLastErr(out, CGit::GIT_CMD_GETONEFILE));
		}
		::SetFileAttributes(file2, FILE_ATTRIBUTE_READONLY);
	}
	else
	{
		if (PathIsRelative(pPath2->GetWinPath()))
		{
			file2 = g_Git.CombinePath(pPath2);
#ifndef TGIT_TESTS_ONLY
			title2.Format(IDS_DIFF_WCNAME, static_cast<LPCWSTR>(pPath2->GetGitPathString()));
#else
			title2 = pPath2->GetGitPathString() + L": Working Tree";
#endif
		}
		else
		{
			file2 = pPath2->GetWinPathString();
			title2 = pPath2->GetWinPathString();
		}
	}

	ui.LaunchDiff({ { file2, title2, g_Git.CombinePath(pPath2), rev2Hash },
				{ file1, title1, g_Git.CombinePath(pPath), rev1Hash },
				bAlternativeTool, jumpToLine });
	return {};
}

std::expected<void, CString> CGitDiff::DiffCommit(HWND hWnd, const CTGitPath& path, const GitRev* r1, const GitRev* r2, bool bAlternative)
{
	return DiffCommit(hWnd, path, path, r1, r2, bAlternative);
}

std::expected<void, CString> CGitDiff::DiffCommit(HWND hWnd, const CTGitPath& path1, const CTGitPath& path2, const GitRev* r1, const GitRev* r2, bool bAlternative)
{
	return DiffCommit(hWnd, path1, path2, r1, r2, bAlternative, GetDefaultGitDiffUI());
}

std::expected<void, CString> CGitDiff::DiffCommit(HWND hWnd, const CTGitPath& path1, const CTGitPath& path2, const GitRev* r1, const GitRev* r2, bool bAlternative, IGitDiffUI& ui)
{
	if (path1.GetWinPathString().IsEmpty())
		ui.ShowCommitDiff(hWnd, nullptr, *r2, *r1);
	else if (path1.IsDirectory())
		ui.ShowCommitDiff(hWnd, &path1, *r2, *r1);
	else
		return Diff(hWnd, &path1, &path2, r1->m_CommitHash.ToString(), r2->m_CommitHash.ToString(), false, false, 0, bAlternative, true, ui);
	return {};
}

std::expected<void, CString> CGitDiff::DiffCommit(HWND hWnd, const CTGitPath& path, const CString& r1, const CString& r2, bool bAlternative)
{
	return DiffCommit(hWnd, path, path, r1, r2, bAlternative, GetDefaultGitDiffUI());
}

std::expected<void, CString> CGitDiff::DiffCommit(HWND hWnd, const CTGitPath& path1, const CTGitPath& path2, const CString& r1, const CString& r2, bool bAlternative)
{
	return DiffCommit(hWnd, path1, path2, r1, r2, bAlternative, GetDefaultGitDiffUI());
}

std::expected<void, CString> CGitDiff::DiffCommit(HWND hWnd, const CTGitPath& path1, const CTGitPath& path2, const CString& r1, const CString& r2, bool bAlternative, IGitDiffUI& ui)
{
	if (path1.GetWinPathString().IsEmpty())
	{
		ui.ShowCommitDiff(hWnd, nullptr, r2, r1);
	}
	else if (path1.IsDirectory())
	{
		ui.ShowCommitDiff(hWnd, &path1, r2, r1);
	}
	else
		return Diff(hWnd, &path1, &path2, r1, r2, false, false, 0, bAlternative, true, ui);
	return {};
}
