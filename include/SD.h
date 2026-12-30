// Desktop sim: the Teensy SD library, backed by a folder on disk.
// "/project1/scene0.txt" on the card is  <sd root>/project1/scene0.txt  here.
#pragma once

#include <Arduino.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <memory>
#include <vector>

// fcntl.h's O_* values don't fit SdFat's 8-bit open flags, so use SdFat's values.
#include <fcntl.h>
#undef O_RDONLY
#undef O_WRONLY
#undef O_RDWR
#undef O_APPEND
#undef O_CREAT
#undef O_TRUNC
#undef O_EXCL
#undef O_SYNC
#undef O_ACCMODE
#define O_RDONLY 0x00
#define O_WRONLY 0x01
#define O_RDWR 0x02
#define O_AT_END 0x04
#define O_APPEND 0x08
#define O_CREAT 0x10
#define O_TRUNC 0x20
#define O_EXCL 0x40
#define O_SYNC 0x80
#define O_READ O_RDONLY
#define O_WRITE O_WRONLY
#define O_ACCMODE (O_RDONLY | O_WRONLY | O_RDWR)

#define FILE_READ O_RDONLY
#define FILE_WRITE (O_RDWR | O_CREAT | O_AT_END)
#define FILE_WRITE_BEGIN (O_RDWR | O_CREAT)

#include "desktop_sd.h"

// Copies share the open file, as on the Teensy.
struct DesktopFileState {
	FILE *handle = nullptr;
	bool is_directory = false;
	std::string host_path;
	std::string entry_name;
	std::vector<std::string> entries;
	size_t next_entry = 0;
	~DesktopFileState() { if (handle) fclose(handle); }
};

class File : public Stream {
	public:
	File() {}
	virtual ~File() {}

	// card path, e.g. "/project1/scene0.txt"
	bool open_path(const char *card_path, int mode);

	explicit operator bool() const { return state && (state->handle || state->is_directory); }

	int available() override;
	int read() override;
	int peek() override;
	int read(void *buffer, size_t size);
	size_t write(uint8_t byte) override;
	size_t write(const uint8_t *buffer, size_t size) override;
	using Print::write;
	void flush() override;

	void close();
	uint64_t size();
	uint64_t position();
	bool getModifyTime(DateTimeFields &fields);	// false if the file isn't there
	bool seek(uint64_t position);
	bool truncate(uint64_t length = 0);

	const char *name() const { return state ? state->entry_name.c_str() : ""; }
	bool isDirectory() const { return state && state->is_directory; }
	bool isDir() const { return isDirectory(); }
	File openNextFile(int mode = FILE_READ);
	void rewindDirectory() { if (state) state->next_entry = 0; }

	protected:
	FILE *handle() const { return state ? state->handle : nullptr; }
	std::shared_ptr<DesktopFileState> state;
};

// SdFat's own files (SdFile, FsFile): the same thing, opened by method or by SD.sdfs.open()
// instead of by SD.open(), with SdFat's names for a few things.
class SdFile : public File {
	public:
	SdFile() {}
	SdFile(const File &file) : File(file) {}
	bool open(const char *path, int mode = FILE_READ) { close(); return open_path(path, mode); }
	bool openNext(File *directory, int mode = FILE_READ);
	// the name's length, or 0 if it doesn't fit (SdFat v2)
	size_t getName(char *buffer, size_t size) const {
		if (!buffer || size == 0)
			return 0;
		const size_t length = strlen(name());
		if (length + 1 > size)
			return 0;
		memcpy(buffer, name(), length + 1);
		return length;
	}
	bool isOpen() const { return (bool)*this; }
	uint64_t fileSize() { return size(); }
	// SdFat's close() says whether it worked (the Teensy SD library's doesn't)
	bool close() {
		const bool was_open = (bool)*this;
		File::close();
		return was_open;
	}
	// A line, with its line ending, into buffer (at most size - 1 characters): its length, or -1
	// at the end of the file (SdFat's fgets, without the delimiter choice)
	int fgets(char *buffer, int size);
	// the last change, packed as FAT does it: FS_YEAR(date), FS_HOUR(time)... unpack them
	bool getModifyDateTime(uint16_t *date, uint16_t *time);
};
typedef SdFile FsFile;
typedef SdFile ExFile;
typedef SdFile FatFile;

// SdFat's FAT date and time packing (FsDateTime.h)
#define FS_YEAR(date) (1980 + ((date) >> 9))
#define FS_MONTH(date) (((date) >> 5) & 0x0F)
#define FS_DAY(date) ((date) & 0x1F)
#define FS_HOUR(time) ((time) >> 11)
#define FS_MINUTE(time) (((time) >> 5) & 0x3F)
#define FS_SECOND(time) (2 * ((time) & 0x1F))

// SD.sdfs: the SdFat card under the Teensy's SD, whose files don't need allocating
class DesktopSdFs {
	public:
	FsFile open(const char *path, int mode = FILE_READ);
	bool exists(const char *path);
	bool mkdir(const char *path, bool make_parents = true);
	bool remove(const char *path);
	bool rmdir(const char *path);
	bool rename(const char *from, const char *to);
};

class SDClass {
	public:
	bool begin(uint8_t = 0) { return true; }
	bool mediaPresent() { return true; }
	File open(const char *path, int mode = FILE_READ);
	File open(const String &path, int mode = FILE_READ) { return open(path.c_str(), mode); }
	bool exists(const char *path);
	bool exists(const String &path) { return exists(path.c_str()); }
	bool mkdir(const char *path);
	bool remove(const char *path);
	bool rmdir(const char *path);
	bool rename(const char *from, const char *to);
	uint64_t totalSize() { return 1ULL << 32; }
	uint64_t usedSize() { return 0; }
	void setMediaDetectPin(uint8_t) {}
	DesktopSdFs sdfs;
};
extern SDClass SD;

// SdFat-style card objects, for code that declares its own
class SdFat : public SDClass {};
typedef SdFat SdFs;
typedef SdFat SdExFat;
#define SdioConfig(x) 0
#define FIFO_SDIO 0
#define SD_CONFIG 0
