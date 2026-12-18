#include "CsvReader.h"
#include <utility>

void CsvReader::readNextRow(std::istream& str)
{
	std::string line;
	m_data.clear();
	if (!std::getline(str, line))
	{
		return;
	}

	std::size_t start = 0;
	while (true)
	{
		auto end = line.find(m_separator, start);
		std::string cell = line.substr(start, end - start);
		cell.erase(0, cell.find_first_not_of(" \t\r"));
		cell.erase(cell.find_last_not_of(" \t\r") + 1);
		m_data.push_back(std::move(cell));
		if (end == std::string::npos)
		{
			break;
		}
		start = end + 1;
	}
}

std::size_t CsvReader::size() const
{
	return m_data.size();
}

std::string const& CsvReader::operator[](std::size_t index) const
{
	return m_data.at(index);
}

std::istream& operator>>(std::istream& str, CsvReader& data)
{
	data.readNextRow(str);
	return str;
}
