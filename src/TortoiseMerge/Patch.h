// TortoiseGitMerge - a Diff/Patch program

// Copyright (C) 2006-2008, 2014 - TortoiseSVN
// Copyright (C) 2012-2013, 2018-2019, 2021-2023, 2026 - Sven Strickroth <email@cs-ware.de>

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
#include "FileTextLines.h"


#define PATCHSTATE_REMOVED	0
#define PATCHSTATE_ADDED	1
#define PATCHSTATE_CONTEXT	2

/**
 * \ingroup TortoiseMerge
 *
 * Handles unified diff files, parses them and also is able to
 * apply those diff files.
 */
class CPatch
{
public:
	CPatch();
	~CPatch();

	BOOL		OpenUnifiedDiffFile(const CString& filename);
	int			PatchFile(const int strip, const int nIndex, const CString& sPath, const CString& sSavePath = L"", const CString& sBaseFile = L"", const bool force = false);
	int			GetNumberOfFiles() const { return static_cast<int>(m_arFileDiffs.size()); }
	CString		GetFilename(int nIndex);
	CString		GetRevision(int nIndex);
	CString		GetFilename2(int nIndex);
	CString		GetRevision2(int nIndex);
	CString		GetFullPath(const CString& sPath, int nIndex, int fileno = 0);
	CString		GetErrorMessage() const  {return m_sErrorMessage;}
	/// names of files with binary changes which were skipped while parsing
	const std::vector<CString>& GetSkippedBinaryFiles() const { return m_skippedBinaryFiles; }
	/// names of submodules with changes which were skipped while parsing
	const std::vector<CString>& GetSkippedSubmodules() const { return m_skippedSubmodules; }
	CString		CheckPatchPath(const CString& path);

protected:
	void		FreeMemory();
	BOOL		HasExpandedKeyWords(const CString& line) const;
	int			CountMatches(const CString& path);
	int			CountDirMatches(const CString& path);
	CString		RemoveUnicodeBOM(const CString& str) const;
	bool		HasUnicodeBOM(const CString& str) const;

	BOOL		ParsePatchFile(CFileTextLines &PatchLines);

	/**
	 * Strips the filename by removing m_nStrip prefixes.
	 */
	CString		Strip(const CString& filename) const;
	struct Chunk
	{
		LONG					lRemoveStart = 0;
		LONG					lRemoveLength = 0;
		LONG					lAddStart = 0;
		LONG					lAddLength = 0;
		CStringArray			arLines;
		CStdDWORDArray			arLinesStates;
		std::vector<EOL>		arEOLs;
	};

	struct Chunks
	{
		CString					sFilePath;
		CString					sRevision;
		CString					sFilePath2;
		CString					sRevision2;
		std::vector<std::unique_ptr<Chunk>>	chunks;
		int						oldHasBom = -1;
		int						newHasBom = -1;
	};

	std::vector<std::unique_ptr<Chunks>>	m_arFileDiffs;
	CString						m_sErrorMessage;
	std::vector<CString>		m_skippedBinaryFiles;
	std::vector<CString>		m_skippedSubmodules;
	CFileTextLines::UnicodeType m_UnicodeType = CFileTextLines::UnicodeType::AUTOTYPE;

	/**
	 * Defines how many prefixes are removed from the paths in the
	 * patch file. This allows applying patches which contain absolute
	 * paths or a prefix which differs in the patch and the working copy.
	 * Example: A filename like "/home/ts/my-working-copy/dir/file.txt"
	 * stripped by 4 prefixes is interpreted as "dir/file.txt"
	 */
	int							m_nStrip = 0;

#ifdef GOOGLETEST_INCLUDE_GTEST_GTEST_H_
public:
	const auto& GetChunks(int index) const { return m_arFileDiffs[index]->chunks; };
#endif
};
