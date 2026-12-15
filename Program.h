#ifndef MENU_H
#define MENU_H

#include "Roster.h"
#include "Pipeline.h"
#include "Score.h"
#include "Storage.h"
#include "ReportManager.h"

// Responsibility: CLI - reads user input, calls corresponding class, hands results to Report

class Program {
public:
    Program(const std::string& dataFile);

    void run();

private:
    Roster roster;
    Pipeline pipeline;
    Storage storage;

    void showOptions() const;
    void handleAddArtist();
    void handleAddRelease();
    void handleListReleases();
    void handleImportCsv();
    void handleShowMetrics();
    void handleLogMetrics();
    void handleShowArtist();
    void handleRanking();
    void handleSave();
    void handleLoad();
};

#endif