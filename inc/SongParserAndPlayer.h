#pragma once

#include <stdint.h>
#include <string>
#include <unistd.h>
#include <vector>

/// @brief  Base class for a song parser
class SongParserAndPlayer
{
public:
	/// @brief Default constructor
	SongParserAndPlayer() = default;

	/// @brief Parse the song file which contains notes to play
	/// @param filename Name of the song file
	void parseSongFile(const std::string& filename);

	/// @brief Play the song 
	void playSong();

protected:

	void playNote(uint32_t frequency, uint32_t length);

	void writeToFile(const std::string& filepath, const std::string& value);

	/// @brief Frequency of the notes to play
	std::vector<uint32_t> _noteFrequency;

	/// @brief Length of the notes to play in ms
	std::vector<uint32_t> _noteLength;

	/// @brief Delay before next music note to play in ms
	std::vector<uint32_t> _noteDelay;
};
