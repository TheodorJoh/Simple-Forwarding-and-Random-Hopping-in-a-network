simple Txc1
{
    parameters:
        volatile double delayTime @unit(s);
        double lossProbability;
        volatile double transmissionTime @unit(s);
    gates:
        inout gate[];
}

simple Txc2
{
    parameters:
        volatile double delayTime @unit(s);
        double lossProbability;
        volatile double transmissionTime @unit(s);
        string forwardingAlgorithm;
    gates:
        inout gate[];
}

//
// Two instances (tic and toc) of Txc1 connected both ways.
// Tic and toc will pass messages to one another.
//
network multihop
{
    submodules:
        node[6]: Txc1;
    connections:
        node[0].gate++ <--> { delay = 100ms;} <--> node[1].gate++;
        node[1].gate++ <--> { delay = 100ms;} <--> node[2].gate++;
        node[2].gate++ <--> { delay = 100ms;} <--> node[3].gate++;
        node[3].gate++ <--> { delay = 100ms;} <--> node[4].gate++;
        node[4].gate++ <--> { delay = 100ms;} <--> node[5].gate++;
}

network reliability
{
    submodules:
        node[6]: Txc2;
    connections:
        node[0].gate++ <--> { delay = 10ms;} <--> node[1].gate++;
        node[1].gate++ <--> { delay = 10ms;} <--> node[2].gate++;
        node[1].gate++ <--> { delay = 10ms;} <--> node[3].gate++;
        node[2].gate++ <--> { delay = 10ms;} <--> node[4].gate++;
        node[3].gate++ <--> { delay = 10ms;} <--> node[4].gate++;
        node[4].gate++ <--> { delay = 10ms;} <--> node[5].gate++;
}