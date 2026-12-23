#pragma once

// One function per command. argc/argv = the arguments after the command name.
// The return value is the exit code (0 = success).
int cmdInit(int argc, char** argv);
int cmdAdd(int argc, char** argv);
int cmdStatus(int argc, char** argv);
int cmdCommit(int argc, char** argv);
int cmdCheckout(int argc, char** argv);
int cmdBranch(int argc, char** argv);
int cmdLog(int argc, char** argv);
int cmdStash(int argc, char** argv);
int cmdUndo(int argc, char** argv);
int cmdLsFiles(int argc, char** argv);
int cmdMerge(int argc, char** argv);
int cmdGc(int argc, char** argv);
int cmdObjects(int argc, char** argv);
