#include <catch2/catch_test_macros.hpp>
#include <iostream>
#include <sstream>
#include "CampusCompass.h"
using namespace std;

// ─────────────────────────────────────────
// Helper — redirects cout, runs commands, returns output
// ─────────────────────────────────────────

static string runCommands(const string& input) {
    CampusCompass compass;
    compass.ParseCSV("data/edges.csv", "data/classes.csv");

    ostringstream output;
    streambuf* old = cout.rdbuf(output.rdbuf());

    istringstream ss(input);
    int n; ss >> n; ss.ignore();
    string line;
    for (int i = 0; i < n; i++) {
        getline(ss, line);
        compass.ParseCommand(line);
    }

    cout.rdbuf(old);
    return output.str();
}

// ═════════════════════════════════════════
// TEST 1: Invalid Commands (required: >= 5)
// ═════════════════════════════════════════

TEST_CASE("Invalid Commands Extended", "[invalid]") {

    // name contains digit
    REQUIRE(runCommands(R"(1
insert "A11y" 45679999 1 1 COP3530
)") == "unsuccessful\n");

    // name contains special character
    REQUIRE(runCommands(R"(1
insert "Josh@Smith" 12345678 1 1 COP3530
)") == "unsuccessful\n");

    // UFID too short (7 digits)
    REQUIRE(runCommands(R"(1
insert "Alex" 1234567 1 1 COP3530
)") == "unsuccessful\n");

    // UFID too long (9 digits)
    REQUIRE(runCommands(R"(1
insert "Alex" 123456789 1 1 COP3530
)") == "unsuccessful\n");

    // UFID contains letters
    REQUIRE(runCommands(R"(1
insert "Alex" 1234567a 1 1 COP3530
)") == "unsuccessful\n");

    // 0 classes
    REQUIRE(runCommands(R"(1
insert "Alex" 11111111 1 0 COP3530
)") == "unsuccessful\n");

    // more than 6 classes
    REQUIRE(runCommands(R"(1
insert "Alex" 22222222 1 7 COP3530 CDA3101 MAC2311 EEL3701 COP3502 COP3503 COP3504
)") == "unsuccessful\n");

    // class code lowercase
    REQUIRE(runCommands(R"(1
insert "Alex" 33333333 1 1 cop3530
)") == "unsuccessful\n");

    // class code wrong format (digits before letters)
    REQUIRE(runCommands(R"(1
insert "Alex" 44444444 1 1 3530COP
)") == "unsuccessful\n");

    // class code too short
    REQUIRE(runCommands(R"(1
insert "Alex" 55555555 1 1 COP353
)") == "unsuccessful\n");

    // class code too long
    REQUIRE(runCommands(R"(1
insert "Alex" 66666666 1 1 COP35300
)") == "unsuccessful\n");

    // duplicate UFID
    REQUIRE(runCommands(R"(2
insert "Alex" 12345678 1 1 COP3530
insert "Bob" 12345678 1 1 MAC2311
)") == "successful\nunsuccessful\n");

    // misspelled command
    REQUIRE(runCommands(R"(1
insrt "Alex" 77777777 1 1 COP3530
)") == "unsuccessful\n");

    // completely unknown command
    REQUIRE(runCommands(R"(1
deleteEverything
)") == "unsuccessful\n");

    // n says 2 classes but only 1 provided
    REQUIRE(runCommands(R"(1
insert "Alex" 88888888 1 2 COP3530
)") == "unsuccessful\n");

    // empty name
    REQUIRE(runCommands(R"(1
insert "" 99999991 1 1 COP3530
)") == "unsuccessful\n");
}

// ═════════════════════════════════════════
// TEST 2: Edge Cases (required: >= 3)
// ═════════════════════════════════════════

TEST_CASE("Edge Cases Extended", "[edge]") {

    // remove student that doesn't exist
    REQUIRE(runCommands(R"(1
remove 99999999
)") == "unsuccessful\n");

    // dropClass on student that doesn't exist
    REQUIRE(runCommands(R"(1
dropClass 99999999 COP3530
)") == "unsuccessful\n");

    // dropClass on class student doesn't have
    REQUIRE(runCommands(R"(2
insert "Josh" 12345678 1 1 COP3530
dropClass 12345678 MAC2311
)") == "successful\nunsuccessful\n");

    // dropClass last class — student auto-removed, subsequent remove fails
    REQUIRE(runCommands(R"(3
insert "Josh" 12345678 1 1 COP3530
dropClass 12345678 COP3530
remove 12345678
)") == "successful\nsuccessful\nunsuccessful\n");

    // replaceClass with code student already has
    REQUIRE(runCommands(R"(2
insert "Josh" 12345678 1 2 COP3530 MAC2311
replaceClass 12345678 COP3530 MAC2311
)") == "successful\nunsuccessful\n");

    // replaceClass with oldCode student doesn't have
    REQUIRE(runCommands(R"(2
insert "Josh" 12345678 1 1 COP3530
replaceClass 12345678 MAC2311 CDA3101
)") == "successful\nunsuccessful\n");

    // replaceClass on student that doesn't exist
    REQUIRE(runCommands(R"(1
replaceClass 99999999 COP3530 MAC2311
)") == "unsuccessful\n");

    // removeClass on class with no students enrolled
    REQUIRE(runCommands(R"(1
removeClass COP3530
)") == "unsuccessful\n");

    // removeClass drops student who had only that class
    REQUIRE(runCommands(R"(3
insert "Josh" 12345678 1 1 COP3530
removeClass COP3530
remove 12345678
)") == "successful\n1\nunsuccessful\n");

    // removeClass keeps students who have other classes
    REQUIRE(runCommands(R"(4
insert "Josh" 12345678 1 2 COP3530 MAC2311
removeClass COP3530
remove 12345678
remove 12345678
)") == "successful\n1\nsuccessful\nunsuccessful\n");

    // checkEdgeStatus on non-existent edge
    REQUIRE(runCommands(R"(1
checkEdgeStatus 1 3
)") == "DNE\n");

    // isConnected on disconnected node (node 40 / ENC1102 is unreachable)
    REQUIRE(runCommands(R"(1
isConnected 1 40
)") == "unsuccessful\n");

    // isConnected on same node
    REQUIRE(runCommands(R"(1
isConnected 1 1
)") == "successful\n");

    // toggleEdge then toggle back — should be open again
    REQUIRE(runCommands(R"(3
checkEdgeStatus 1 2
toggleEdgesClosure 1 1 2
checkEdgeStatus 1 2
)") == "open\nsuccessful\nclosed\n");

    REQUIRE(runCommands(R"(4
checkEdgeStatus 1 2
toggleEdgesClosure 1 1 2
toggleEdgesClosure 1 1 2
checkEdgeStatus 1 2
)") == "open\nsuccessful\nsuccessful\nopen\n");

    // insert student with exactly 6 classes (maximum)
    REQUIRE(runCommands(R"(1
insert "Josh" 12345678 1 6 COP3530 MAC2311 CDA3101 EEL3701 PHY2048 IDS2935
)") == "successful\n");

    // insert student with exactly 1 class (minimum)
    REQUIRE(runCommands(R"(1
insert "Josh" 12345678 1 1 COP3530
)") == "successful\n");
}

// ═════════════════════════════════════════
// TEST 3: dropClass, removeClass, remove, replaceClass
// ═════════════════════════════════════════

TEST_CASE("Core Commands Extended", "[commands]") {

    // ── remove ──
    // basic remove
    REQUIRE(runCommands(R"(2
insert "Josh" 12345678 1 1 COP3530
remove 12345678
)") == "successful\nsuccessful\n");

    // remove same student twice
    REQUIRE(runCommands(R"(3
insert "Josh" 12345678 1 1 COP3530
remove 12345678
remove 12345678
)") == "successful\nsuccessful\nunsuccessful\n");

    // ── dropClass ──
    // basic dropClass
    REQUIRE(runCommands(R"(2
insert "Josh" 12345678 1 2 COP3530 MAC2311
dropClass 12345678 COP3530
)") == "successful\nsuccessful\n");

    // dropClass same code twice
    REQUIRE(runCommands(R"(3
insert "Josh" 12345678 1 2 COP3530 MAC2311
dropClass 12345678 COP3530
dropClass 12345678 COP3530
)") == "successful\nsuccessful\nunsuccessful\n");

    // ── replaceClass ──
    // basic replaceClass
    REQUIRE(runCommands(R"(2
insert "Josh" 12345678 1 2 COP3530 MAC2311
replaceClass 12345678 COP3530 CDA3101
)") == "successful\nsuccessful\n");

    // replaceClass then try same old code again
    REQUIRE(runCommands(R"(3
insert "Josh" 12345678 1 2 COP3530 MAC2311
replaceClass 12345678 COP3530 CDA3101
replaceClass 12345678 COP3530 EEL3701
)") == "successful\nsuccessful\nunsuccessful\n");

    // ── removeClass ──
    // remove from multiple students, check count
    REQUIRE(runCommands(R"(4
insert "Student A" 10000001 1 1 COP3530
insert "Student B" 10000002 1 1 COP3530
insert "Student C" 10000003 1 1 COP3530
removeClass COP3530
)") == "successful\nsuccessful\nsuccessful\n3\n");

    // removeClass only removes correct class, leaves others
    REQUIRE(runCommands(R"(5
insert "Student A" 10000001 1 2 COP3530 MAC2311
insert "Student B" 10000002 1 1 COP3530
removeClass COP3530
remove 10000001
remove 10000002
)") == "successful\nsuccessful\n2\nsuccessful\nunsuccessful\n");

    // from sample input/output
    REQUIRE(runCommands(R"(6
insert "Student A" 10000001 1 1 COP3502
insert "Student B" 10000002 1 1 COP3502
insert "Student C" 10000003 1 2 COP3502 MAC2311
dropClass 10000001 COP3502
remove 10000001
removeClass COP3502
)") == "successful\nsuccessful\nsuccessful\nsuccessful\nunsuccessful\n2\n");

    // removeClass called twice on same class
    REQUIRE(runCommands(R"(3
insert "Josh" 12345678 1 1 COP3530
removeClass COP3530
removeClass COP3530
)") == "successful\n1\nunsuccessful\n");
}

// ═════════════════════════════════════════
// TEST 4: printShortestEdges with toggled edges (required: 2pts)
// All distances verified via Dijkstra on edges.csv
// MAC2311 at node 18; only edges into 18: 15-18, 17-18, 18-25, 18-34
// PHY2048 at node 56; only edge into 56: 49-56
// ═════════════════════════════════════════

TEST_CASE("printShortestEdges with toggled edges Extended", "[shortest]") {

    // ── basic reachability from node 1 ──
    REQUIRE(runCommands(R"(2
insert "Brian" 10000001 1 2 COP3530 MAC2311
printShortestEdges 10000001
)") == "successful\nTime For Shortest Edges: Brian\nCOP3530: 23\nMAC2311: 18\n");

    // ── classes sorted lexicographically ──
    REQUIRE(runCommands(R"(2
insert "Brian" 10000001 1 3 COP3530 MAC2311 CDA3101
printShortestEdges 10000001
)") == "successful\nTime For Shortest Edges: Brian\nCDA3101: 23\nCOP3530: 23\nMAC2311: 18\n");

    // ── reachable then unreachable after toggle ──
    {
        CampusCompass compass;
        compass.ParseCSV("data/edges.csv", "data/classes.csv");

        ostringstream output;
        streambuf* old = cout.rdbuf(output.rdbuf());

        compass.ParseCommand("insert \"Brian\" 35459999 1 1 MAC2311");
        output.str(""); // clear insert's "successful"

        // before — reachable, distance 18
        compass.ParseCommand("printShortestEdges 35459999");
        string before = output.str();
        output.str("");
        REQUIRE(before == "Time For Shortest Edges: Brian\nMAC2311: 18\n");

        // close all edges into node 18
        compass.ParseCommand("toggleEdgesClosure 4 15 18 17 18 18 25 18 34");
        output.str(""); // clear toggle's "successful"

        // after — unreachable
        compass.ParseCommand("printShortestEdges 35459999");
        string after = output.str();
        cout.rdbuf(old);
        REQUIRE(after == "Time For Shortest Edges: Brian\nMAC2311: -1\n");
    }

    // ── PHY2048 reachable then unreachable ──
    {
        CampusCompass compass;
        compass.ParseCSV("data/edges.csv", "data/classes.csv");

        ostringstream output;
        streambuf* old = cout.rdbuf(output.rdbuf());

        compass.ParseCommand("insert \"Alex\" 11111111 1 1 PHY2048");
        output.str(""); // clear insert's "successful"

        // before — reachable, distance 20
        compass.ParseCommand("printShortestEdges 11111111");
        string before = output.str();
        output.str("");
        REQUIRE(before == "Time For Shortest Edges: Alex\nPHY2048: 20\n");

        // close only edge into node 56
        compass.ParseCommand("toggleEdgesClosure 1 49 56");
        output.str(""); // clear toggle's "successful"

        // after — unreachable
        compass.ParseCommand("printShortestEdges 11111111");
        string after = output.str();
        cout.rdbuf(old);
        REQUIRE(after == "Time For Shortest Edges: Alex\nPHY2048: -1\n");
    }

    // ── toggle back on — should be reachable again ──
    {
        CampusCompass compass;
        compass.ParseCSV("data/edges.csv", "data/classes.csv");

        ostringstream output;
        streambuf* old = cout.rdbuf(output.rdbuf());

        compass.ParseCommand("insert \"Alex\" 11111111 1 1 PHY2048");
        output.str(""); // clear insert's "successful"

        compass.ParseCommand("toggleEdgesClosure 1 49 56"); // close
        output.str(""); // clear toggle's "successful"

        compass.ParseCommand("printShortestEdges 11111111");
        string closed = output.str();
        output.str("");

        compass.ParseCommand("toggleEdgesClosure 1 49 56"); // reopen
        output.str(""); // clear toggle's "successful"

        compass.ParseCommand("printShortestEdges 11111111");
        string reopened = output.str();
        cout.rdbuf(old);

        REQUIRE(closed   == "Time For Shortest Edges: Alex\nPHY2048: -1\n");
        REQUIRE(reopened == "Time For Shortest Edges: Alex\nPHY2048: 20\n");
    }

    // ── ENC1102 always unreachable (node 40 disconnected) ──
    REQUIRE(runCommands(R"(2
insert "Alex" 11111111 1 1 ENC1102
printShortestEdges 11111111
)") == "successful\nTime For Shortest Edges: Alex\nENC1102: -1\n");
}
// ═════════════════════════════════════════
// TEST 5: checkEdgeStatus and toggleEdgesClosure
// ═════════════════════════════════════════

TEST_CASE("Edge Status and Toggle Extended", "[edges]") {

    // existing edge is open
    REQUIRE(runCommands(R"(1
checkEdgeStatus 1 2
)") == "open\n");

    // non-existent edge
    REQUIRE(runCommands(R"(1
checkEdgeStatus 1 3
)") == "DNE\n");

    // toggle closes edge
    REQUIRE(runCommands(R"(2
toggleEdgesClosure 1 1 2
checkEdgeStatus 1 2
)") == "successful\nclosed\n");

    // toggle twice reopens edge
    REQUIRE(runCommands(R"(3
toggleEdgesClosure 1 1 2
toggleEdgesClosure 1 1 2
checkEdgeStatus 1 2
)") == "successful\nsuccessful\nopen\n");

    // direction shouldn't matter
    REQUIRE(runCommands(R"(3
toggleEdgesClosure 1 1 2
checkEdgeStatus 2 1
checkEdgeStatus 1 2
)") == "successful\nclosed\nclosed\n");

    // multiple edges in one toggle command
    REQUIRE(runCommands(R"(3
toggleEdgesClosure 2 1 2 1 4
checkEdgeStatus 1 2
checkEdgeStatus 1 4
)") == "successful\nclosed\nclosed\n");
}

// ═════════════════════════════════════════
// TEST 6: isConnected
// ═════════════════════════════════════════

TEST_CASE("isConnected Extended", "[connected]") {

    // directly connected nodes
    REQUIRE(runCommands(R"(1
isConnected 1 2
)") == "successful\n");

    // connected via path
    REQUIRE(runCommands(R"(1
isConnected 1 14
)") == "successful\n");

    // disconnected node (40 is unreachable)
    REQUIRE(runCommands(R"(1
isConnected 1 40
)") == "unsuccessful\n");

    // close edge between only connection, then check
    // node 56 only connects via 49-56
    REQUIRE(runCommands(R"(3
isConnected 1 56
toggleEdgesClosure 1 49 56
isConnected 1 56
)") == "successful\nsuccessful\nunsuccessful\n");
}

// ═════════════════════════════════════════
// TEST 7: insert validation comprehensive
// ═════════════════════════════════════════

TEST_CASE("Insert Validation Extended", "[insert]") {

    // valid insert
    REQUIRE(runCommands(R"(1
insert "Josh Smith" 12345678 1 1 COP3530
)") == "successful\n");

    // name with space is valid
    REQUIRE(runCommands(R"(1
insert "Josh Smith" 12345678 1 1 COP3530
)") == "successful\n");

    // name with only spaces is invalid
    REQUIRE(runCommands(R"(1
insert "   " 12345678 1 1 COP3530
)") == "unsuccessful\n");

    // all 6 classes valid
    REQUIRE(runCommands(R"(1
insert "Josh" 12345678 1 6 COP3530 MAC2311 CDA3101 EEL3701 PHY2048 IDS2935
)") == "successful\n");

    // class code with mixed case invalid
    REQUIRE(runCommands(R"(1
insert "Josh" 12345678 1 1 Cop3530
)") == "unsuccessful\n");

    // UFID with leading zeros valid (8 digits)
    REQUIRE(runCommands(R"(1
insert "Josh" 00000001 1 1 COP3530
)") == "successful\n");
}
