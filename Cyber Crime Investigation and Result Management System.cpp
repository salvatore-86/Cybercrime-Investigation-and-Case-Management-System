#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdlib>
#include <limits>
#include <windows.h>
#include <conio.h>
using namespace std;
const int MAX_INVESTIGATORS = 10;
const int MAX_QUEUE = 100;
const int MAX_HISTORY = 100;
struct Case
{
    int id;
    string complainant, category, description, priority, status;
    int investigatorID;
    Case* next;
}
;
struct Evidence
{
    int evidenceID, caseID;
    string type, description, reference;
    Evidence* next;
};
struct Investigator
{
    int id;
    string name, specialization;
};
struct History
{
    int caseID;
    string oldStatus, newStatus;
}3;
Case* head = NULL;
Evidence* evidenceHead = NULL;
Investigator investigators[MAX_INVESTIGATORS];
int investigatorCount = 0;
int pendingQueue[MAX_QUEUE];
int frontIndex = -1, rearIndex = -1;
History historyStack[MAX_HISTORY];
int top = -1;
int nextCaseID = 1004, nextEvidenceID = 104;
// Function prototypes
void saveData();
void rebuildQueue();
void loadData();
Case* findCase(int id);
void registerComplaint();
void displayAllCases();
void pauseScreen();
void clearExistingData();
void freeAllMemory();
string getText(const string& prompt);
void setColor(int color)
{
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}
void heading(const string& s)
{
    setColor(11);
    cout << "\n============================================\n  " << s << "\n============================================\n";
    setColor(7);
}
void moduleHeading(const string& s)
{
    setColor(14);
    cout << "\n---------- " << s << " ----------\n";
    setColor(7);
}
void successMessage(const string& s)
{
    setColor(10);
    cout << "\n" << s << "\n";
    setColor(7);
}
void errorMessage(const string& s)
{
    setColor(12);
    cout << "\n" << s << "\n";
    setColor(7);
}
// ---------------- LOGIN / AUTHENTICATION ----------------
// Login credentials: username = admin, password = 12345
string getPassword()
{
    string password;
    char ch;
    while (true)
    {
        ch = _getch();
        if (ch == 13)
        {
            // Enter
            cout << endl;
            break;
        }
        else if (ch == 8)
        {
            // Backspace
            if (!password.empty())
            {
                password.erase(password.size() - 1);
                cout << "\b \b";
            }
        }
        else if (ch >= 32 && ch <= 126)
        {
            password += ch;
            cout << '.';
        }
    }
    return password;
}
bool login()
{
    const string correctUsername = "admin";
    const string correctPassword = "12345";
    const int maxAttempts = 3;
    heading("LOGIN");
    cout << "\n";
    for (int attempt = 1; attempt <= maxAttempts; attempt++)
    {
        string username = getText("Enter Username: ");
        cout << "Enter Password: ";
        string password = getPassword();
        if (username == correctUsername && password == correctPassword)
        {
            successMessage("Login successful. Welcome, Administrator!");
            pauseScreen();
            return true;
        }
        errorMessage("Incorrect username or password.");
        if (attempt < maxAttempts) cout << "Attempts remaining: " << (maxAttempts - attempt) << "\n\n";
    }
    errorMessage("Maximum login attempts exceeded. Access denied.");
    return false;
}
// Strict integer input: rejects empty input and values such as "12abc".
int getNumber(const string& prompt)
{
    string s;
    while (true)
    {
        cout << prompt;
        if (!getline(cin, s)) return 0;
        stringstream ss(s);
        int value;
        char extra;
        if ((ss >> value) && !(ss >> extra)) return value;
        errorMessage("Invalid input. Please enter a valid number.");
    }
}
string getText(const string& prompt)
{
    string s;
    while (true)
    {
        cout << prompt;
        if (!getline(cin, s)) return "";
        // The text-file format uses | as a field separator.
        if (s.find('|') == string::npos) return s;
        errorMessage("The character | is not allowed. Please enter the text again.");
    }
}
void pauseScreen()
{
    cout << "\nPress Enter to continue...";
    string ignored;
    getline(cin, ignored);
}
int priorityValue(const string& p)
{
    if (p == "High" || p == "high") return 3;
    if (p == "Medium" || p == "medium") return 2;
    return 1;
}
string getPriority()
{
    while (true)
    {
        string p = getText("Enter Priority (High/Medium/Low): ");
        if (p == "High" || p == "high") return "High";
        if (p == "Medium" || p == "medium") return "Medium";
        if (p == "Low" || p == "low") return "Low";
        errorMessage("Invalid priority. Enter High, Medium or Low.");
    }
}
string getStatus()
{
    while (true)
    {
        string s = getText("Enter Status (Pending/Under Investigation/Resolved): ");
        if (s == "Pending" || s == "pending") return "Pending";
        if (s == "Under Investigation" || s == "under investigation") return "Under Investigation";
        if (s == "Resolved" || s == "resolved") return "Resolved";
        errorMessage("Invalid status.");
    }
}
// ---------------- CASE LINKED LIST ----------------
void addCaseRecord(int id, const string& name, const string& category, const string& description, const string& priority, const string& status, int investigatorID)
{
    Case* n = new Case;
    n->id = id;
    n->complainant = name;
    n->category = category;
    n->description = description;
    n->priority = priority;
    n->status = status;
    n->investigatorID = investigatorID;
    n->next = NULL;
    if (head == NULL) head = n;
    else
    {
        Case* p = head;
        while (p->next != NULL) p = p->next;
        p->next = n;
    }
}
Case* findCase(int id)
{
    Case* p = head;
    while (p != NULL)
    {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}
void displayOneCase(Case* c)
{
    if (!c) return;
    cout << "\nCase ID: CC-" << c->id << "\nComplainant: " << c->complainant << "\nCrime Category: " << c->category << "\nDescription: " << c->description << "\nPriority: " << c->priority << "\nStatus: " << c->status;
    if (c->investigatorID == 0) cout << "\nInvestigator: Not Assigned\n";
    else cout << "\nInvestigator ID: " << c->investigatorID << "\n";
    cout << "--------------------------------------------\n";
}
void displayAllCases()
{
    moduleHeading("ALL REGISTERED CASES");
    if (!head)
    {
        errorMessage("No cases are available.");
        return;
    }
    cout << "\nLinked List: HEAD";
    Case* p = head;
    while (p)
    {
        cout << " -> [CC-" << p->id << "]";
        p = p->next;
    }
    cout << " -> NULL\n";
    p = head;
    while (p)
    {
        displayOneCase(p);
        p = p->next;
    }
}
void registerComplaint()
{
    moduleHeading("COMPLAINT REGISTRATION");
    string name = getText("Enter Complainant Name: ");
    string cat = getText("Enter Crime Category: ");
    string desc = getText("Enter Complaint Description: ");
    string pri = getPriority();
    addCaseRecord(nextCaseID, name, cat, desc, pri, "Pending", 0);
    cout << "\nNew Case ID: CC-" << nextCaseID << "\n";
    nextCaseID++;
    rebuildQueue();
    saveData();
    successMessage("Complaint registered successfully!");
}
// ---------------- CASE MANAGEMENT ----------------
void updateCase()
{
    moduleHeading("UPDATE CASE DETAILS");
    int id = getNumber("Enter Case ID: ");
    Case* c = findCase(id);
    if (!c)
    {
        errorMessage("Case not found.");
        return;
    }
    cout << "1. Update Complainant Name\n2. Update Crime Category\n" << "3. Update Description\n4. Update Priority\n";
    int ch = getNumber("Enter Choice: ");
    if (ch == 1) c->complainant = getText("Enter New Name: ");
    else if (ch == 2) c->category = getText("Enter New Category: ");
    else if (ch == 3) c->description = getText("Enter New Description: ");
    else if (ch == 4) c->priority = getPriority();
    else
    {
        errorMessage("Invalid choice.");
        return;
    }
    saveData();
    successMessage("Case updated successfully!");
}
// Remove all history entries belonging to a case while preserving
// the relative order of the remaining stack entries.
void removeCaseHistory(int caseID)
{
    int writeIndex = 0;
    for (int readIndex = 0; readIndex <= top; readIndex++)
    {
        if (historyStack[readIndex].caseID != caseID)
        {
            if (writeIndex != readIndex) historyStack[writeIndex] = historyStack[readIndex];
            writeIndex++;
        }
    }
    top = writeIndex - 1;
}
void deleteCase()
{
    moduleHeading("DELETE CASE");
    int id = getNumber("Enter Case ID to Delete: ");
    Case* p = head;
    Case* prev = NULL;
    while (p && p->id != id)
    {
        prev = p;
        p = p->next;
    }
    if (!p)
    {
        errorMessage("Case not found.");
        return;
    }
    if (!prev) head = p->next;
    else prev->next = p->next;
    delete p;
    // Remove evidence belonging to the deleted case.
    Evidence* e = evidenceHead;
    Evidence* ep = NULL;
    while (e)
    {
        if (e->caseID == id)
        {
            Evidence* doomed = e;
            if (!ep) evidenceHead = e->next;
            else ep->next = e->next;
            e = e->next;
            delete doomed;
        }
        else
        {
            ep = e;
            e = e->next;
        }
    }
    // Prevent obsolete undo records from blocking valid history entries.
    removeCaseHistory(id);
    rebuildQueue();
    saveData();
    successMessage("Case and its evidence records deleted.");
}
void caseManagementModule()
{
    int ch;
    do
    {
        moduleHeading("CASE MANAGEMENT MODULE");
        cout << "1. Display All Cases\n2. Update Case Details\n" << "3. Delete Case\n0. Back to Main Menu\n";
        ch = getNumber("Enter Choice: ");
        if (ch == 1) displayAllCases();
        else if (ch == 2) updateCase();
        else if (ch == 3) deleteCase();
        else if (ch != 0) errorMessage("Invalid choice.");
        if (ch != 0) pauseScreen();
    }
    while (ch != 0);
}
// ---------------- CASE SEARCH ----------------
void searchCase()
{
    moduleHeading("CASE SEARCHING - LINEAR SEARCH");
    int id = getNumber("Enter Case ID to Search: ");
    Case* p = head;
    int steps = 0;
    cout << "\nSearch path:\n";
    while (p)
    {
        steps++;
        cout << "Step " << steps << ": Checking CC-" << p->id << "\n";
        if (p->id == id)
        {
            successMessage("Case Found!");
            displayOneCase(p);
            cout << "Search steps: " << steps << "\n";
            return;
        }
        p = p->next;
    }
    errorMessage("Case not found.");
    cout << "Search steps: " << steps << "\n";
}
// ---------------- INVESTIGATORS ARRAY ----------------
void displayInvestigators()
{
    moduleHeading("AVAILABLE INVESTIGATORS");
    if (investigatorCount == 0)
    {
        errorMessage("No investigators available.");
        return;
    }
    for (int i = 0; i < investigatorCount; i++) cout << "\nID: " << investigators[i].id << "\nName: " << investigators[i].name << "\nSpecialization: " << investigators[i].specialization << "\n-----------------------------\n";
}
void assignInvestigator()
{
    moduleHeading("ASSIGN INVESTIGATOR");
    int caseID = getNumber("Enter Case ID: ");
    Case* c = findCase(caseID);
    if (!c)
    {
        errorMessage("Case not found.");
        return;
    }
    displayInvestigators();
    int invID = getNumber("Enter Investigator ID: ");
    for (int i = 0; i < investigatorCount; i++)
    {
        if (investigators[i].id == invID)
        {
            c->investigatorID = invID;
            saveData();
            successMessage("Investigator assigned successfully!");
            return;
        }
    }
    errorMessage("Investigator ID not found.");
}
void investigatorModule()
{
    int ch;
    do
    {
        moduleHeading("INVESTIGATOR MANAGEMENT MODULE");
        cout << "1. Display Investigators\n2. Assign Investigator to Case\n" << "0. Back to Main Menu\n";
        ch = getNumber("Enter Choice: ");
        if (ch == 1) displayInvestigators();
        else if (ch == 2) assignInvestigator();
        else if (ch != 0) errorMessage("Invalid choice.");
        if (ch != 0) pauseScreen();
    }
    while (ch != 0);
}
// ---------------- DIGITAL EVIDENCE LINKED LIST ----------------
void addEvidence()
{
    moduleHeading("ADD DIGITAL EVIDENCE DETAILS");
    int id = getNumber("Enter Related Case ID: ");
    if (!findCase(id))
    {
        errorMessage("Case not found.");
        return;
    }
    Evidence* e = new Evidence;
    e->evidenceID = nextEvidenceID++;
    e->caseID = id;
    e->type = getText("Enter Evidence Type: ");
    e->description = getText("Enter Evidence Description: ");
    e->reference = getText("Enter Evidence Reference Name: ");
    e->next = NULL;
    if (!evidenceHead) evidenceHead = e;
    else
    {
        Evidence* p = evidenceHead;
        while (p->next) p = p->next;
        p->next = e;
    }
    saveData();
    cout << "Evidence ID: E" << e->evidenceID << "\n";
    successMessage("Evidence details added successfully!");
}
void displayEvidence()
{
    moduleHeading("DIGITAL EVIDENCE RECORDS");
    if (!evidenceHead)
    {
        errorMessage("No evidence records available.");
        return;
    }
    cout << "\nEvidence List: HEAD";
    Evidence* p = evidenceHead;
    while (p)
    {
        cout << " -> [E" << p->evidenceID << "]";
        p = p->next;
    }
    cout << " -> NULL\n";
    p = evidenceHead;
    while (p)
    {
        cout << "\nEvidence ID: E" << p->evidenceID << "\nRelated Case: CC-" << p->caseID << "\nType: " << p->type << "\nDescription: " << p->description << "\nReference: " << p->reference << "\n-----------------------------\n";
        p = p->next;
    }
}
void evidenceModule()
{
    int ch;
    do
    {
        moduleHeading("DIGITAL EVIDENCE MANAGEMENT MODULE");
        cout << "1. Add Evidence Details\n2. Display Evidence Records\n" << "0. Back to Main Menu\n";
        ch = getNumber("Enter Choice: ");
        if (ch == 1) addEvidence();
        else if (ch == 2) displayEvidence();
        else if (ch != 0) errorMessage("Invalid choice.");
        if (ch != 0) pauseScreen();
    }
    while (ch != 0);
}
// ---------------- CIRCULAR PENDING QUEUE ----------------
int queueIsEmpty()
{
    return frontIndex == -1;
}
int queueIsFull()
{
    return (rearIndex + 1) % MAX_QUEUE == frontIndex;
}
int queueContains(int id)
{
    if (queueIsEmpty()) return 0;
    int i = frontIndex;
    while (true)
    {
        if (pendingQueue[i] == id) return 1;
        if (i == rearIndex) break;
        i = (i + 1) % MAX_QUEUE;
    }
    return 0;
}
void enqueue(int id)
{
    if (queueIsFull() || queueContains(id)) return;
    if (queueIsEmpty()) frontIndex = rearIndex = 0;
    else rearIndex = (rearIndex + 1) % MAX_QUEUE;
    pendingQueue[rearIndex] = id;
}
int dequeue()
{
    if (queueIsEmpty()) return -1;
    int id = pendingQueue[frontIndex];
    if (frontIndex == rearIndex) frontIndex = rearIndex = -1;
    else frontIndex = (frontIndex + 1) % MAX_QUEUE;
    return id;
}
void rebuildQueue()
{
    frontIndex = rearIndex = -1;
    Case* p = head;
    while (p)
    {
        if (p->status == "Pending") enqueue(p->id);
        p = p->next;
    }
}
void displayPendingQueue()
{
    moduleHeading("PENDING COMPLAINT QUEUE - FIFO");
    if (queueIsEmpty())
    {
        errorMessage("No pending complaints.");
        return;
    }
    cout << "\nFRONT";
    int i = frontIndex;
    while (true)
    {
        cout << " -> CC-" << pendingQueue[i];
        if (i == rearIndex) break;
        i = (i + 1) % MAX_QUEUE;
    }
    cout << " <- REAR\n";
}
bool pushHistory(int id, const string& oldS, const string& newS)
{
    if (top >= MAX_HISTORY - 1) return false;
    ++top;
    historyStack[top].caseID = id;
    historyStack[top].oldStatus = oldS;
    historyStack[top].newStatus = newS;
    return true;
}
void processNextComplaint()
{
    moduleHeading("PROCESS NEXT PENDING COMPLAINT");
    int id = dequeue();
    if (id == -1)
    {
        errorMessage("Pending queue is empty.");
        return;
    }
    Case* c = findCase(id);
    if (c && c->status == "Pending")
    {
        if (!pushHistory(c->id, c->status, "Under Investigation"))
        {
            rebuildQueue();
            errorMessage("History stack is full. No change made.");
            return;
        }
        c->status = "Under Investigation";
        cout << "Processed Case: CC-" << id << "\n";
        rebuildQueue();
        saveData();
        successMessage("Oldest pending complaint processed successfully!");
    }
    else
    {
        rebuildQueue();
        errorMessage("This case is no longer pending.");
    }
}
void pendingQueueModule()
{
    int ch;
    do
    {
        moduleHeading("PENDING COMPLAINT QUEUE MODULE");
        cout << "1. Display Pending Queue\n2. Process Next Complaint\n" << "0. Back to Main Menu\n";
        ch = getNumber("Enter Choice: ");
        if (ch == 1) displayPendingQueue();
        else if (ch == 2) processNextComplaint();
        else if (ch != 0) errorMessage("Invalid choice.");
        if (ch != 0) pauseScreen();
    }
    while (ch != 0);
}
// ---------------- PRIORITY BUBBLE SORT ----------------
void sortCasesByPriority()
{
    moduleHeading("CASE PRIORITY - BUBBLE SORT");
    int count = 0;
    Case* p = head;
    while (p)
    {
        count++;
        p = p->next;
    }
    if (count == 0)
    {
        errorMessage("No cases available to sort.");
        return;
    }
    Case** arr = new Case*[count];
    p = head;
    for (int i = 0; i < count; i++)
    {
        arr[i] = p;
        p = p->next;
    }
    cout << "\nBefore Sorting:\n";
    for (int i = 0; i < count; i++) cout << "CC-" << arr[i]->id << " - " << arr[i]->priority << "\n";
    for (int i = 0; i < count - 1; i++)
    {
        for (int j = 0; j < count - i - 1; j++)
        {
            if (priorityValue(arr[j]->priority) < priorityValue(arr[j + 1]->priority))
            {
                Case* temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
        }
    }
    cout << "\nAfter Bubble Sort (High to Low):\n";
    for (int i = 0; i < count; i++) cout << "CC-" << arr[i]->id << " - " << arr[i]->priority << "\n";
    cout << "Sorted order: ";
    for (int i = 0; i < count; i++)
    {
        cout << "[CC-" << arr[i]->id << "]";
        if (i < count - 1) cout << " -> ";
    }
    cout << "\n";
    delete[] arr;
    successMessage("Bubble Sort completed. Original linked-list order is unchanged.");
}
// ---------------- INVESTIGATION STATUS ----------------
void updateInvestigationStatus()
{
    moduleHeading("UPDATE INVESTIGATION STATUS");
    int id = getNumber("Enter Case ID: ");
    Case* c = findCase(id);
    if (!c)
    {
        errorMessage("Case not found.");
        return;
    }
    cout << "Current Status: " << c->status << "\n";
    string newS = getStatus();
    if (newS == c->status)
    {
        errorMessage("New status is the same as current status.");
        return;
    }
    if (!pushHistory(c->id, c->status, newS))
    {
        errorMessage("History stack is full. Status not changed.");
        return;
    }
    c->status = newS;
    rebuildQueue();
    saveData();
    successMessage("Investigation status updated successfully!");
}
// ---------------- HISTORY STACK AND UNDO ----------------
void displayHistory()
{
    moduleHeading("INVESTIGATION HISTORY STACK");
    if (top == -1)
    {
        errorMessage("History stack is empty.");
        return;
    }
    cout << "\n          TOP\n           |\n";
    for (int i = top; i >= 0; i--) cout << " [CC-" << historyStack[i].caseID << "] " << historyStack[i].oldStatus << " -> " << historyStack[i].newStatus << "\n";
    cout << "\nMost recent action is at the TOP.\n";
}
void undoLastAction()
{
    moduleHeading("UNDO LAST SUPPORTED ACTION");
    if (top == -1)
    {
        errorMessage("No action available to undo.");
        return;
    }
    History h = historyStack[top];
    Case* c = findCase(h.caseID);
    // Normally prevented by removeCaseHistory(), retained as a safety check.
    if (!c)
    {
        --top;
        errorMessage("Related case no longer exists. Obsolete history entry removed.");
        return;
    }
    c->status = h.oldStatus;
    --top;
    cout << "Restored Case: CC-" << h.caseID << "\nRestored Status: " << h.oldStatus << "\n";
    rebuildQueue();
    saveData();
    successMessage("Last status update has been undone!");
}
void historyModule()
{
    int ch;
    do
    {
        moduleHeading("INVESTIGATION HISTORY AND UNDO MODULE");
        cout << "1. View Investigation History\n2. Undo Last Status Update\n" << "0. Back to Main Menu\n";
        ch = getNumber("Enter Choice: ");
        if (ch == 1) displayHistory();
        else if (ch == 2) undoLastAction();
        else if (ch != 0) errorMessage("Invalid choice.");
        if (ch != 0) pauseScreen();
    }
    while (ch != 0);
}
// ---------------- FILE HANDLING ----------------
void saveData()
{
    bool saveOK = true;
    ofstream cf("cases.txt");
    if (!cf)
    {
        errorMessage("Unable to open cases.txt for saving.");
        saveOK = false;
    }
    else
    {
        Case* c = head;
        while (c)
        {
            cf << c->id << '|' << c->complainant << '|' << c->category << '|' << c->description << '|' << c->priority << '|' << c->status << '|' << c->investigatorID << "\n";
            c = c->next;
        }
        if (!cf) saveOK = false;
        cf.close();
    }
    ofstream ef("evidence.txt");
    if (!ef)
    {
        errorMessage("Unable to open evidence.txt for saving.");
        saveOK = false;
    }
    else
    {
        Evidence* e = evidenceHead;
        while (e)
        {
            ef << e->evidenceID << '|' << e->caseID << '|' << e->type << '|' << e->description << '|' << e->reference << "\n";
            e = e->next;
        }
        if (!ef) saveOK = false;
        ef.close();
    }
    ofstream inf("investigators.txt");
    if (!inf)
    {
        errorMessage("Unable to open investigators.txt for saving.");
        saveOK = false;
    }
    else
    {
        for (int i = 0; i < investigatorCount; i++) inf << investigators[i].id << '|' << investigators[i].name << '|' << investigators[i].specialization << "\n";
        if (!inf) saveOK = false;
        inf.close();
    }
    if (!saveOK) errorMessage("One or more files could not be saved completely.");
}
void clearExistingData()
{
    while (head)
    {
        Case* t = head;
        head = head->next;
        delete t;
    }
    while (evidenceHead)
    {
        Evidence* t = evidenceHead;
        evidenceHead = evidenceHead->next;
        delete t;
    }
    investigatorCount = 0;
    nextCaseID = 1001;
    nextEvidenceID = 101;
    frontIndex = rearIndex = -1;
    // History belongs to the previous in-memory data set.
    top = -1;
}
void addDefaultEvidence(int eid, int cid, const string& type, const string& desc, const string& ref)
{
    Evidence* e = new Evidence;
    e->evidenceID = eid;
    e->caseID = cid;
    e->type = type;
    e->description = desc;
    e->reference = ref;
    e->next = NULL;
    if (!evidenceHead) evidenceHead = e;
    else
    {
        Evidence* p = evidenceHead;
        while (p->next) p = p->next;
        p->next = e;
    }
}
void loadData()
{
    clearExistingData();
    string line;
    // Load case records.
    ifstream cf("cases.txt");
    while (getline(cf, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string f[7];
        int k = 0;
        while (k < 7 && getline(ss, f[k], '|')) k++;
        if (k != 7) continue;
        stringstream idStream(f[0]), invStream(f[6]);
        int id, inv;
        char extra;
        if (!(idStream >> id) || (idStream >> extra)) continue;
        if (!(invStream >> inv) || (invStream >> extra)) continue;
        addCaseRecord(id, f[1], f[2], f[3], f[4], f[5], inv);
        if (id >= nextCaseID) nextCaseID = id + 1;
    }
    cf.close();
    // Load investigator records.
    ifstream inf("investigators.txt");
    while (getline(inf, line) && investigatorCount < MAX_INVESTIGATORS)
    {
        stringstream ss(line);
        string f[3];
        int k = 0;
        while (k < 3 && getline(ss, f[k], '|')) k++;
        if (k != 3) continue;
        stringstream idStream(f[0]);
        int id;
        char extra;
        if (!(idStream >> id) || (idStream >> extra)) continue;
        investigators[investigatorCount].id = id;
        investigators[investigatorCount].name = f[1];
        investigators[investigatorCount].specialization = f[2];
        investigatorCount++;
    }
    inf.close();
    // Load evidence records.
    ifstream ef("evidence.txt");
    while (getline(ef, line))
    {
        if (line.empty()) continue;
        stringstream ss(line);
        string f[5];
        int k = 0;
        while (k < 5 && getline(ss, f[k], '|')) k++;
        if (k != 5) continue;
        stringstream eidStream(f[0]), caseStream(f[1]);
        int eid, cid;
        char extra;
        if (!(eidStream >> eid) || (eidStream >> extra)) continue;
        if (!(caseStream >> cid) || (caseStream >> extra)) continue;
        addDefaultEvidence(eid, cid, f[2], f[3], f[4]);
        if (eid >= nextEvidenceID) nextEvidenceID = eid + 1;
    }
    ef.close();
    // Seed sample data if files are new or empty.
    if (investigatorCount == 0)
    {
        investigators[0].id = 501;
        investigators[0].name = "Ayesha Khan";
        investigators[0].specialization = "Network Security";
        investigators[1].id = 502;
        investigators[1].name = "Usman Ali";
        investigators[1].specialization = "Digital Forensics";
        investigators[2].id = 503;
        investigators[2].name = "Hassan Ahmed";
        investigators[2].specialization = "Cybercrime Analysis";
        investigatorCount = 3;
    }
    if (!head)
    {
        addCaseRecord(1001, "Ali", "Hacking", "Unauthorized account access", "Medium", "Pending", 0);
        addCaseRecord(1002, "Ahmed", "Online Fraud", "Online payment fraud complaint", "High", "Pending", 0);
        addCaseRecord(1003, "Sara", "Identity Theft", "Fake identity used online", "Low", "Pending", 0);
        nextCaseID = 1004;
    }
    if (!evidenceHead)
    {
        addDefaultEvidence(101, 1001, "Screenshot", "Suspicious login screenshot", "Login_Screenshot");
        addDefaultEvidence(102, 1002, "Email Record", "Fraud email record", "Email_Record");
        addDefaultEvidence(103, 1003, "Chat Record", "Cybercrime chat conversation", "Chat_Record");
        nextEvidenceID = 104;
    }
    rebuildQueue();
    saveData();
}
void fileModule()
{
    int ch;
    do
    {
        moduleHeading("FILE HANDLING AND DATA STORAGE MODULE");
        cout << "1. Save Records to Files\n2. Load Records from Files\n" << "0. Back to Main Menu\n";
        ch = getNumber("Enter Choice: ");
        if (ch == 1)
        {
            saveData();
            successMessage("All records saved to text files.");
        }
        else if (ch == 2)
        {
            loadData();
            successMessage("Records loaded successfully.");
        }
        else if (ch != 0)
        {
            errorMessage("Invalid choice.");
        }
        if (ch != 0) pauseScreen();
    }
    while (ch != 0);
}
// ---------------- MODULE SUBMENUS ----------------
void oneOptionModule(const string& title, const string& option, void (*action)())
{
    int ch;
    do
    {
        moduleHeading(title);
        cout << "1. " << option << "\n0. Back to Main Menu\n";
        ch = getNumber("Enter Choice: ");
        if (ch == 1) action();
        else if (ch != 0) errorMessage("Invalid choice.");
        if (ch != 0) pauseScreen();
    }
    while (ch != 0);
}
void mainMenu()
{
    int ch;
    do
    {
        heading("CYBERCRIME INVESTIGATION SYSTEM");
        cout << "1. Complaint Registration Module\n" << "2. Case Management Module\n" << "3. Case Searching Module\n" << "4. Investigator Management Module\n" << "5. Digital Evidence Management Module\n" << "6. Pending Complaint Queue Module\n" << "7. Case Priority and Sorting Module\n" << "8. Investigation Status Module\n" << "9. Investigation History and Undo Module\n" << "10. File Handling and Data Storage Module\n" << "0. Exit Program\n";
        ch = getNumber("\nEnter Your Choice: ");
        switch (ch)
        {
            case 1: oneOptionModule("COMPLAINT REGISTRATION MODULE", "Register New Complaint", registerComplaint);
            break;
            case 2: caseManagementModule();
            break;
            case 3: oneOptionModule("CASE SEARCHING MODULE", "Search Case by ID", searchCase);
            break;
            case 4: investigatorModule();
            break;
            case 5: evidenceModule();
            break;
            case 6: pendingQueueModule();
            break;
            case 7: oneOptionModule("CASE PRIORITY AND SORTING MODULE", "Sort Cases by Priority", sortCasesByPriority);
            break;
            case 8: oneOptionModule("INVESTIGATION STATUS MODULE", "Update Investigation Status", updateInvestigationStatus);
            break;
            case 9: historyModule();
            break;
            case 10: fileModule();
            break;
            case 0: saveData();
            successMessage("Data saved. Exiting the system. Goodbye!");
            break;
            default: errorMessage("Invalid main menu choice.");
        }
        if (ch != 0) pauseScreen();
    }
    while (ch != 0);
}
// Release all dynamically allocated linked-list nodes before exit.
void freeAllMemory()
{
    while (head)
    {
        Case* t = head;
        head = head->next;
        delete t;
    }
    while (evidenceHead)
    {
        Evidence* t = evidenceHead;
        evidenceHead = evidenceHead->next;
        delete t;
    }
}
int main()
{
    SetConsoleTitle("Cybercrime Investigation and Case Management System");
    if (!login()) return 0;
    loadData();
    mainMenu();
    freeAllMemory();
    return 0;
}
