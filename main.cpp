// Recursive File Explorer - Main program
// This is where all of the user interface lives.
#include <filesystem>
#include <fstream> // Using fstream to modify files or folders.
#include <iostream>
#include "FileNode.h"
#include "utilities.h" // Used for CenterText & printBar
#include "help.h"      // Used for help menu.

using namespace std;
namespace fs = filesystem; // Using fs as a shortcut for filesystem header.

// Builds a new tree for target. Returns nullptr if the path can't be used.
Node *loadTree(const fs::path &target)
{
    // error_code collects any error instead of throwing exception.
    error_code ec;
    fs::path clean = fs::canonical(target, ec); // Absolute and clean, fails if not found.
    if (ec)
    {
        // Path does not exist, tell user and the program does not build anything.
        cout << "Path not found: " << target << endl;
        return nullptr;
    }
    // Recursively read folder from disk and puts into a tree of nodes.
    return buildFromPath(clean);
}

// Prints a message and reads one line. Returns false when input ends, this is for the menu.
bool prompt(const string &message, string &input)
{
    cout << message;
    // getline reads whole line (spaces included) into input.
    // The stream converts to false if reading failed, such as at end of input.
    return static_cast<bool>(getline(cin, input));
}

/* This function is called whenever the starting folder is not found.
   Lets user type path or have folder created.
*/

Node *chooseStartFolder(fs::path &target)
{
    while (true)
    {
        cout << "\nStarting folder is not found, what would you like to do?\n"
             << "1. Type in a folder name.\n"
             << "2. Create \"" << target.string() << "\" for me\n"
             << "3. Exit\n";
        int choice = getIntegerInput("Please choose an option:\n");

        if (choice == 1)
        {
            string input;
            if (!prompt("Path: ", input) || input.empty())
                continue;
            Node *root = loadTree(input); // Prints its own error if the path is bad.
            if (root != nullptr)
            {
                target = fs::canonical(input);
                return root;
            }
        }
        else if (choice == 2)
        {
            // create_directories makes the folder and any missing parents.
            error_code ec;
            fs::create_directories(target, ec);
            if (ec)
            {
                cout << "Could not create folder: " << target << endl;
                continue;
            }
            Node *root = loadTree(target);
            if (root != nullptr)
            {
                target = fs::canonical(target);
                return root;
            }
        }
        else if (choice == 3)
        {
            return nullptr;
        }
        else
        {
            cout << "Invalid choice." << endl;
        }
    }
}
// Clears terminal screen and moves cursor to top left.
void clearScreen()
{
    // \033[2J erases screen, \033[H moves cursor to top left.
    // flush makes sure the codes are sent right away.
    cout << "\033[2J\033[H" << flush;
}

// Pause function waits for user to press enter so they can read output.
void pause()
{
    cout << "\nPress Enter to continue...";
    string dummy;        // The text typed is thrown away.
    getline(cin, dummy); // Blocks until the user presses Enter.
}

int main(int argc, char *argv[])
{
    // Use the folder given on the command line, or test_folder if none was given.
    fs::path target = (argc > 1) ? argv[1] : "test_folder";

    // Build the tree. If the folder doesn't exist, quit with an error code.
    Node *root = loadTree(target);
    if (root == nullptr)
    {
        root = chooseStartFolder(target);
        if (root == nullptr)
            return 1; // User chose to exit.
    }
    else
    {
        // Store the full path so later relative paths and the safety checks work.
        target = fs::canonical(target);
    }

    // Holds choice
    int choice;
    // Making menu
    // Do-while loop runs the menu at least once and repeats until the user chooses the number 9 to exit.
    do
    {
        clearScreen();
        printBar(54);
        centerText("RECURSIVE FILE EXPLORER - Hunter Roberson (Charmanita)", 54);
        printBar(54);

        displayMenu(); // Displays menu using utilities.

        // Receive user input with input validation from utilities.
        choice = getIntegerInput("Please choose a menu option:\n");

        // Menu choices
        switch (choice)
        {
        case 1:
            // Prints file tree
            printTree(root, 0);
            break;

        case 2:
            // Adds up every file in the tree.
            cout << formatSize(totalSize(root)) << " (" << totalSize(root) << " bytes)" << endl;
            break;

        case 3:
        {
            // Braces give this case its own scope so "term" can be declared.
            string term;

            /* && stops at the first false part: read a term, make sure it isn't empty.
               then search. search() prints the matches and returns how many it found. */

            if (prompt("Name contains: ", term) && !term.empty() && search(root, term, root->name) == 0)
                cout << "Well, looks like there's no matches, you may have typed it incorrectly. Please try again." << endl;
            break;
        }
        case 4:
        {
            // Open another folder.
            string input;
            // Leave case if input ended or user typed nothing.
            if (!prompt("Path: ", input) || input.empty())
                break;
            fs::path next = target / input; // Absolute input replaces target.
            // Build the new tree first, so a bad path doesn't lose the current one.
            Node *newRoot = loadTree(next);
            if (newRoot != nullptr)
            {
                freeTree(root); // free old tree before replacing it.
                root = newRoot;
                target = fs::canonical(next);
            }
            break;
        }
        case 5:
        {
            // Refresh: rebuild the tree for the same folder to pick up changes on disk.
            Node *newRoot = loadTree(target);
            if (newRoot != nullptr)
            {
                freeTree(root); // Free old tree from memory before replacing.
                root = newRoot;
                target = fs::canonical(target);
            }
            break;
        }
        case 6:
        {
            // Create file or folder.
            string kind;
            if (!prompt("Create file or folder? (file/folder): ", kind) || kind.empty())
                break;

            string name;
            if (!prompt("Name (relative to current folder): ", name) || name.empty())
                break;
            // "/" joins paths, so this is the current folder plus the name.
            fs::path newPath = target / name;
            error_code ec;

            if (kind == "file")
            {
                // Create any missing parent folders first (like "docs/notes.txt").
                if (!newPath.parent_path().empty())
                    fs::create_directories(newPath.parent_path(), ec);

                // Opening a ofstream creates empty file.
                ofstream out(newPath);
                if (!out)
                {
                    cout << "Could not create file: " << newPath << endl;
                    break;
                }
                out.close();
                cout << "Created file: " << newPath << endl;
            }
            else if (kind == "folder")
            {

                /* create_directories returns false if the folder already exists,
                   which is alright. It only fails if ec holds an error. */

                if (!fs::create_directories(newPath, ec) && ec)
                {
                    cout << "Could not create folder: " << newPath << endl;
                    break;
                }
                cout << "Created folder: " << newPath << endl;
            }
            else
            {
                cout << "Invalid type. Enter 'file' for file or 'folder' for folder.\n";
                break;
            }

            // Rebuild the tree so the new item shows up.
            Node *newRoot = loadTree(target);
            if (newRoot != nullptr)
            {
                freeTree(root);
                root = newRoot;
            }
            break;
        }
        case 7:
        {
            // Delete a file or folder.
            string kind;
            if (!prompt("Delete file or folder? (file/folder): ", kind) || kind.empty())
                break;
            // Remember what the user asked for, and reject anything else.
            bool wantFile = (kind == "file");
            bool wantFolder = (kind == "folder");
            if (!wantFile && !wantFolder)
            {
                cout << "Invalid input. Enter either 'file' for file or 'folder' for folder.\n";
                break;
            }

            string name;
            if (!prompt("Name to delete (relative to current folder): ", name) || name.empty())
                break;

            // weakly_canonical cleans up path (like removing "..") even if it does not exist.

            error_code ec;
            fs::path delPath = fs::weakly_canonical(target / name, ec);
            if (ec || !fs::exists(delPath, ec))
            {
                cout << "Item not found: " << (target / name) << endl;
                break;
            }

            // Safety check 1: Never delete the folder you're currently in.
            if (delPath == target)
            {
                cout << "Cannot delete the current root folder.\n";
                break;
            }

            /* Safety check 2: Keep deletions inside the active directory.
               Walk both paths piece by piece. Every piece of target must match the start
               of delPath, so "../something" is refused after weakly_canonical cleans it.
            */
            auto targetIt = target.begin();
            auto delIt = delPath.begin();
            bool insideTarget = true;
            for (; targetIt != target.end(); ++targetIt, ++delIt)
            {
                if (delIt == delPath.end() || *targetIt != *delIt)
                {
                    insideTarget = false;
                    break;
                }
            }
            if (!insideTarget)
            {
                cout << "Refusing to delete outside the current folder.\n";
                break;
            }

            // Make sure item type is the one that the user set.
            bool isDir = fs::is_directory(delPath, ec);
            if (wantFile && isDir)
            {
                cout << "Not a file: " << delPath << endl;
                break;
            }
            if (wantFolder && !isDir)
            {
                cout << "Not a folder: " << delPath << endl;
                break;
            }

            if (wantFolder)
            {
                // Deleting a folder removes everything inside it, so ask first.
                string confirm;
                if (!prompt("Delete folder and all its contents? (Y/N): ", confirm) || (confirm != "y" && confirm != "Y"))
                {
                    cout << "Deletion cancelled.\n";
                    break;
                }

                // remove_all deletes the folder and returns how many items it removed.
                auto removed = fs::remove_all(delPath, ec);
                if (ec)
                {
                    cout << "Could not delete folder: " << delPath << endl;
                    break;
                }
                cout << "Deleted folder (" << removed << " items removed): " << delPath << endl;
            }
            else
            {
                // remove deletes a single file.
                if (!fs::remove(delPath, ec) || ec)
                {
                    cout << "Could not delete file: " << delPath << endl;
                    break;
                }
                cout << "Deleted file: " << delPath << endl;
            }

            // Rebuild tree so deleted item disappears.
            Node *newRoot = loadTree(target);
            if (newRoot != nullptr)
            {
                freeTree(root);
                root = newRoot;
            }
            break;
        }
        case 8:
            // Shows the help text from help.txt
            help();
            break;
        case 9:
            // Goodbye message, then loop condition below ends loop.
            cout << "Thanks for checking out my program! - Hunter Roberson (Charmanita)\n";
            break;

        default:
            // Any number outside of 1-9.
            cout << "Invalid input for menu. Please choose 1-9.\n";
            break;
        }
        // Let user read output before the next loop clears screen.
        if (choice != 9)
            pause();
    } while (choice != 9);

    // Free the whole tree before program ends.
    freeTree(root);
    return 0;
}