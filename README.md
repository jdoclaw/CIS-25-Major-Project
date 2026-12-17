# Scout

Scout is a command-line C++ tool that tracks dated social and streaming numbers for underground rap artists, turns them into growth and momentum scores, and ranks a roster so I can decide who is worth managing.

**Status:** early development. All headers are written, and three features work with tests: adding and listing releases, importing metric snapshots from a CSV file, and saving and loading the roster.

## Class diagram

```mermaid
classDiagram
	class Metric {
		<<enumeration>>
		SpotifyStreams
		InstagramFollowers
	}

	class Stage {
		<<enumeration>>
		Watching
		Contacted
		Meeting
		WorkingTogether
	}

	class Artist {
		-name : std::string
		-region : std::string
		-mainGenre : std::string
		-metricsHistory : vector~Metrics~
		-releases : vector~Release~
		+Artist(name : std::string, region : std::string, mainGenre : std::string)
		+getName() std::string
		+addMetrics(m : Metrics) void
		+addRelease(r : Release) void
	}

	%% one dated snapshot of an artist's numbers
	class Metrics {
		-daysSinceJanFirst : int
		-monthlySpotifyStreams : int
		-instagramFollowers : int
		+Metrics(daysSinceJanFirst : int, monthlySpotifyStreams : int, instagramFollowers : int)
		+getDay() int
		+getValue(m : Metric) int
	}

	class Release {
		-title : std::string
		-daysSinceJanFirst : int
		+Release(title : std::string, daysSinceJanFirst : int)
		+getTitle() std::string
		+getDay() int
	}

	class Score {
		-artist : Artist ptr
		-spotifyWeight : double
		-instagramWeight : double
		-metric : Metric
		-score : double
		+Score(artist : Artist ptr, spotifyWeight : double, instagramWeight : double, metric : Metric)
		+growthRate(m : Metric, windowDays : int) double
		+result() double
	}

	class Pipeline {
		-stages : map~string, Stage~
		+Pipeline()
		+moveArtist(name : std::string, stage : Stage) void
		+getStage(name : std::string) Stage
	}

	class Roster {
		-artists : vector~Artist~
		+Roster()
		+add(a : Artist) bool
		+find(name : std::string) Artist ptr
		+remove(name : std::string) bool
	}

	class Storage {
		-filename : std::string
		+Storage(filename : std::string)
		+save(r : Roster) bool
		+load(r : Roster) bool
	}

	class ReportManager {
		-artist : Artist ptr
		-score : Score ptr
		-metrics : vector~Metrics~ ptr
		-releases : vector~Release~ ptr
		+ReportManager(artist : Artist ptr, score : Score ptr)
		+printArtist() void
		+printMetricsHistory() void
		+printReleases() void
		+printScore() void
	}

	%% result of one CSV import
	class ImportResult {
		+fileOpened : bool
		+imported : int
		+skipped : int
		+errors : vector~string~
	}

	%% reads dated snapshots from a CSV file into artists
	class CsvImporter {
		-filename : std::string
		+CsvImporter(filename : std::string)
		+importInto(r : Roster) ImportResult
	}

	class Program {
		-roster : Roster
		-pipeline : Pipeline
		-storage : Storage
		+Program(dataFile : std::string)
		+run() void
	}

	Artist "1" *-- "*" Metrics : has history of
	Artist "1" *-- "*" Release : has
	Roster "1" *-- "*" Artist : owns
	Program "1" *-- "1" Roster : owns
	Program "1" *-- "1" Pipeline : owns
	Program "1" *-- "1" Storage : owns
	Program ..> Score : creates
	Program ..> ReportManager : creates
	Program ..> CsvImporter : creates
	CsvImporter ..> Roster : adds snapshots to
	CsvImporter ..> Metrics : creates
	CsvImporter ..> ImportResult : returns
	Score "*" --> "1" Artist : scores
	ReportManager "*" --> "1" Artist : reports on
	ReportManager "*" --> "1" Score : reports on
	Pipeline ..> Artist : tracks stage of (by name)
	Storage ..> Roster : saves / loads
	Metrics ..> Metric : uses
	Score ..> Metric : uses
	Pipeline ..> Stage : uses
```

Notes on the design:
- `Score` only calculates. `ReportManager` only prints. `Program` only handles input and calls the others.
- The pipeline stage lives in `Pipeline` (keyed by artist name) so `Artist` stays about identity and data.
- Metric snapshots are raw, dated facts. Growth is calculated on demand by `Score`, never stored.
- `Score` is built from a pointer to an `Artist` and calculates its result in the constructor. `result()` returns it.
- Each enum class has its own header (`Metric.h`, `Stage.h`).
- No separate terminal view class for now: `ReportManager` handles output and `Program` handles input.

## How to run

Requires `g++` and `make`.

```
make          # builds the program as ./scout
./scout       # runs it
make test     # builds and runs the tests
```

## What works

- Add an artist (name, region, main genre) to the roster
- Add a release (title and date) to an artist
- List an artist's releases
- Import metric snapshots from a CSV file (`CsvImporter`): bad rows are skipped and reported, and re-importing a file can't duplicate data
- Show an artist's metrics history
- Save the roster to a file (option 6) and load it back (option 7), including every artist's metric snapshots and releases. Loading replaces what is in memory, and a missing or malformed file leaves your data unchanged
- Tests for the above (`test_releases.cpp`, `test_csv_import.cpp`, `test_storage.cpp`)

Nothing is saved automatically: choose Save (6) before quitting, and Load (7) next time. The data file is `scout_data.txt`. The scoring, ranking, and pipeline features are headers only.

## Save file format

```
ARTIST|Demo Artist A|Bay Area|rap
METRICS|273|12000|3100
RELEASE|Blue Room|120
```

- One record per line, fields separated by `|`
- `METRICS` and `RELEASE` lines belong to the `ARTIST` line above them
- Names, regions, genres, and release titles can't contain `|`. The menu rejects it, and `Storage::save` refuses to write such a roster

## CSV format

```
artist,day,spotify_streams,instagram_followers
Demo Artist A,273,12000,3100
```

- `day` is days since Jan 1, 2026 (Oct 1 is 273, Nov 1 is 304, Dec 1 is 334)
- The header row is optional, and the artist must already be on the roster (add them, or load a saved roster, first)
- Numbers must be whole and non-negative, and fields can't be quoted, so names can't contain commas
- `sample_metrics.csv` is invented demo data for artists named "Demo Artist A" and "Demo Artist B"

## Planned core features

1. Add and view artists
2. Log dated metric snapshots
3. Growth rate calculation
4. Score and ranking
5. Save and load

## Unfinished / stretch

Pipeline board view, artist comparison, spike detection for bought followers, release impact tracking.

Save and load ideas not done yet: load automatically at startup and save on quit, a version line at the top of the save file, writing to a temp file and renaming it so a crash can't destroy the data, escaping `|` so names can contain it, and saving pipeline stages once `Pipeline` is implemented.

## How I used AI

(Log what I asked, what I changed, and what I wrote myself.)
