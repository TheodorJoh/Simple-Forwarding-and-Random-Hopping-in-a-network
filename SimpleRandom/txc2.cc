#include<cstring>
#include<omnetpp.h>

using namespace omnetpp;

double totalSent;
class Txc2 : public cSimpleModule
{
    private:
        cMessage *event = nullptr;
        cMessage *multihopMsg = nullptr;
        long numSent;
        long numReceived;
        long msgCounter;
        cOutVector txVector;
        cOutVector rxVector;
        double avgEndToEndDelay;
        cOutVector e2eVector;
        double lossProbability;
        double lastRx;
        double lastTx;
        double avgIpg;
        double avgIgg;
        std::string forwardingAlgorithm;
        std::vector<long> duplicatePacketList;
    public:
        virtual ~Txc2();
    protected:
        virtual void initialize();
        virtual void handleMessage(cMessage *msg);
        virtual void forwardMessage(cMessage *msg);   
        virtual void finish();
} ;

Define_Module(Txc2);

Txc2::~Txc2()
{
    cancelAndDelete(event);
    delete multihopMsg;
}

void Txc2::initialize()
{
    forwardingAlgorithm = par("forwardingAlgorithm").stdstringValue();
    totalSent = 0;
    avgEndToEndDelay = 0.0;
    avgIpg = 0.0;
    avgIgg = 0.0;
    lastTx = 0.0;
    lastRx = 0.0;
    numSent = 0;
    numReceived = 0;
    msgCounter = 0;
    event = new cMessage("event");
    txVector.setName("txVector");
    rxVector.setName("rxVector");
    e2eVector.setName("e2e");
    lossProbability = par("lossProbability");
    if (getIndex() == 0) 
    {
        msgCounter++;
        EV << "Scheduling first send to a random time\n" << endl;
        char msgname[20];
        sprintf(msgname,"DATA-%ld",msgCounter);
        multihopMsg = new cMessage(msgname);
        scheduleAt(par("delayTime"),event);
    }
}

void Txc2::handleMessage(cMessage *msg)
{
    if(msg == event) {
        EV << "Timeout is over, sending message";
        int n = gateSize("gate");
        int k = n-1;
        if(getIndex()==0){
            
            send(multihopMsg, "gate$o",k);
            duplicatePacketList.push_back(multihopMsg->getTreeId());
            totalSent++;
            numSent++;
            if(numSent > 1){
                double igg = simTime().dbl() - lastTx;
                avgIgg += igg;
            }
            lastTx = simTime().dbl();
            multihopMsg = nullptr;
            txVector.record(msgCounter);
            char msgname[20];
            sprintf(msgname,"DATA-%ld",msgCounter);
            multihopMsg = new cMessage(msgname);
            scheduleAt(simTime()+par("transmissionTime"),event);
        } } else if(uniform(0,1)> lossProbability) {
               if (getIndex() == 5)
        {
           // Message arrived
            EV << "Message " << msg << " arrived.\n";
            numReceived++;
            rxVector.record(numReceived);
            double latency = simTime().dbl() - msg -> getCreationTime().dbl();
            e2eVector.record(latency);
            avgEndToEndDelay += latency;
            if (numReceived > 1) {
                double ipg = simTime().dbl() - lastRx;
                avgIpg += ipg;
            }
            lastRx = simTime().dbl();
            delete msg;

        }
        else{
            if( std::find(duplicatePacketList.begin(),duplicatePacketList.end(),msg->getTreeId()) != duplicatePacketList.end() ){
                EV << "This is a duplicate packet. Deleting. ";
                numReceived++;
                delete msg;
            } else {
                numReceived++;
                EV << "This is the first time we recieve this message\n";
                duplicatePacketList.push_back(msg->getTreeId());
                forwardMessage(msg);
            }
   
    } } 
    else{   
        delete msg;
    }
}


void Txc2::forwardMessage(cMessage *msg)
{
    int n = gateSize("gate");

    if (forwardingAlgorithm == "simple") {
        // Simple broadcasting: send to all neighbors
        for (int i = 0; i < n; i++) {
            send(msg->dup(), "gate$o", i);
            numSent++;
        }
    } else if (forwardingAlgorithm == "random") {
        // Random next hop: pick a neighbor excluding the incoming gate
        int k = intuniform(1, n-1);
        send(msg->dup(), "gate$o", k);
        numSent++;
    }

    delete msg;
}


void Txc2::finish()
{
    EV << "sent: " << numSent << endl;
    EV << "Received: " << numReceived << endl;
    EV << "Avg. Latency" << avgEndToEndDelay/numReceived << endl;

    recordScalar("#sent", numSent);
    recordScalar("#received", numReceived);
    if(getIndex() == 5) {
    if(totalSent > 0) {
    recordScalar("#PDR", (double)numReceived / totalSent * 100.0); }
    else{recordScalar("#PDR", 0);}
    if(numReceived > 0) {recordScalar("#Latency", avgEndToEndDelay/numReceived);}
    else {recordScalar("#Latency", 0);}
    if(numReceived > 1) {recordScalar("IPG", avgIpg/(numReceived-1)); }
    else {recordScalar("IPG", 0);} 
}
    if(getIndex() == 0){
    if(numSent > 1){
        recordScalar("IGG", avgIgg/(numSent-1));}
    else{recordScalar("IGG", 0);} }
}