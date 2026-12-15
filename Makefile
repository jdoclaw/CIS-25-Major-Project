CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra

SOURCES = Metrics.cpp Release.cpp Artist.cpp Roster.cpp Score.cpp \
          Pipeline.cpp Storage.cpp ReportManager.cpp CsvImporter.cpp Program.cpp
HEADERS = $(wildcard *.h)

scout: main.cpp $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) -o scout main.cpp $(SOURCES)

test_releases: test_releases.cpp $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) -o test_releases test_releases.cpp $(SOURCES)

test_csv_import: test_csv_import.cpp $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) -o test_csv_import test_csv_import.cpp $(SOURCES)

test: test_releases test_csv_import
	./test_releases
	./test_csv_import

clean:
	rm -f scout test_releases test_csv_import test_import_tmp.csv

.PHONY: test clean
