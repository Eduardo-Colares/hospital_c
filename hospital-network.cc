/* ==================================================================
 * PROJETO EXPERIMENTAL - REDES DE COMPUTADORES
 * Sistema de Monitoramento Hospitalar Inteligente
 * Simulador: NS-3
 * 
 * DESCRIÇÃO: Simulação de uma rede hospitalar com tráfego crítico
 * (monitoramento de pacientes) e tráfego de dados (prontuários e imagens)
 * ==================================================================*/

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/netanim-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("HospitalNetworkSimulation");

int main (int argc, char *argv[])
{
  // ============================================================
  // CONFIGURAÇÕES INICIAIS E PARÂMETROS DA SIMULAÇÃO
  // ============================================================
  
  // Habilita logs para depuração
  LogComponentEnable ("UdpEchoClientApplication", LOG_LEVEL_INFO);
  LogComponentEnable ("UdpEchoServerApplication", LOG_LEVEL_INFO);
  
  // Parâmetros configuráveis via linha de comando
  uint32_t nMonitoresUTI = 3;        // Número de monitores na UTI
  uint32_t nMonitoresProntoSocorro = 3; // Número de monitores no Pronto Socorro
  uint32_t nWorkstations = 2;        // Número de estações de trabalho
  double simulationTime = 60.0;      // Tempo de simulação em segundos
  
  // Permite modificar parâmetros via linha de comando
  CommandLine cmd;
  cmd.AddValue ("nMonitoresUTI", "Número de monitores na UTI", nMonitoresUTI);
  cmd.AddValue ("nMonitoresProntoSocorro", "Número de monitores no PS", nMonitoresProntoSocorro);
  cmd.AddValue ("simulationTime", "Tempo de simulação", simulationTime);
  cmd.Parse (argc, argv);

  // ============================================================
  // CRIAÇÃO DOS NÓS DA REDE (15 nós no total)
  // ============================================================
  
  NS_LOG_INFO ("Criando os nós da rede hospitalar...");
  
  // Nó principal - Servidor Central
  NodeContainer servidorCentral;
  servidorCentral.Create (1);
  
  // Switch Core (núcleo da rede)
  NodeContainer switchCore;
  switchCore.Create (1);
  
  // Switches de cada departamento
  NodeContainer switchUTI;
  switchUTI.Create (1);
  
  NodeContainer switchProntoSocorro;
  switchProntoSocorro.Create (1);
  
  NodeContainer switchAdministrativo;
  switchAdministrativo.Create (1);
  
  // Dispositivos finais - Monitores de Pacientes (IoT)
  NodeContainer monitoresUTI;
  monitoresUTI.Create (nMonitoresUTI);
  
  NodeContainer monitoresProntoSocorro;
  monitoresProntoSocorro.Create (nMonitoresProntoSocorro);
  
  // Dispositivos finais - Estações de Trabalho e Banco de Dados
  NodeContainer workstations;
  workstations.Create (nWorkstations);
  
  NodeContainer servidorDB;
  servidorDB.Create (1);

  // ============================================================
  // CONFIGURAÇÃO DOS ENLACES POINT-TO-POINT
  // ============================================================
  
  NS_LOG_INFO ("Configurando enlaces de rede...");
  
  // Enlace backbone (alta capacidade): Servidor Central <-> Switch Core
  PointToPointHelper p2pBackbone;
  p2pBackbone.SetDeviceAttribute ("DataRate", StringValue ("1Gbps"));
  p2pBackbone.SetChannelAttribute ("Delay", StringValue ("1ms"));
  
  // Enlaces entre Switch Core e Switches departamentais (médio porte)
  PointToPointHelper p2pDepartamental;
  p2pDepartamental.SetDeviceAttribute ("DataRate", StringValue ("100Mbps"));
  p2pDepartamental.SetChannelAttribute ("Delay", StringValue ("2ms"));
  
  // Enlaces de acesso (dispositivos finais)
  PointToPointHelper p2pAcesso;
  p2pAcesso.SetDeviceAttribute ("DataRate", StringValue ("10Mbps"));
  p2pAcesso.SetChannelAttribute ("Delay", StringValue ("5ms"));

  // ============================================================
  // INSTALAÇÃO DOS DISPOSITIVOS DE REDE (NetDevices)
  // ============================================================
  
  // Backbone: Servidor Central -> Switch Core
  NetDeviceContainer devServidorCore;
  devServidorCore = p2pBackbone.Install (servidorCentral.Get(0), switchCore.Get(0));
  
  // Camada Departamental: Switch Core -> Switches dos Setores
  NetDeviceContainer devCoreUTI;
  devCoreUTI = p2pDepartamental.Install (switchCore.Get(0), switchUTI.Get(0));
  
  NetDeviceContainer devCorePS;
  devCorePS = p2pDepartamental.Install (switchCore.Get(0), switchProntoSocorro.Get(0));
  
  NetDeviceContainer devCoreAdmin;
  devCoreAdmin = p2pDepartamental.Install (switchCore.Get(0), switchAdministrativo.Get(0));
  
  // Camada de Acesso: Switches Setoriais -> Dispositivos Finais
  
  // Conectando Monitores da UTI
  std::vector<NetDeviceContainer> devMonitoresUTI;
  for (uint32_t i = 0; i < nMonitoresUTI; ++i)
    {
      NetDeviceContainer link = p2pAcesso.Install (switchUTI.Get(0), monitoresUTI.Get(i));
      devMonitoresUTI.push_back(link);
    }
  
  // Conectando Monitores do Pronto Socorro
  std::vector<NetDeviceContainer> devMonitoresPS;
  for (uint32_t i = 0; i < nMonitoresProntoSocorro; ++i)
    {
      NetDeviceContainer link = p2pAcesso.Install (switchProntoSocorro.Get(0), monitoresProntoSocorro.Get(i));
      devMonitoresPS.push_back(link);
    }
  
  // Conectando Workstations
  std::vector<NetDeviceContainer> devWorkstations;
  for (uint32_t i = 0; i < nWorkstations; ++i)
    {
      NetDeviceContainer link = p2pAcesso.Install (switchAdministrativo.Get(0), workstations.Get(i));
      devWorkstations.push_back(link);
    }
  
  // Conectando Servidor de Banco de Dados
  NetDeviceContainer devDB;
  devDB = p2pAcesso.Install (switchAdministrativo.Get(0), servidorDB.Get(0));

  // ============================================================
  // INSTALAÇÃO DA PILHA DE PROTOCOLOS TCP/IP
  // ============================================================
  
  NS_LOG_INFO ("Instalando pilha TCP/IP...");
  
  InternetStackHelper stack;
  
  // Instalando em todos os nós
  stack.Install (servidorCentral);
  stack.Install (switchCore);
  stack.Install (switchUTI);
  stack.Install (switchProntoSocorro);
  stack.Install (switchAdministrativo);
  stack.Install (monitoresUTI);
  stack.Install (monitoresProntoSocorro);
  stack.Install (workstations);
  stack.Install (servidorDB);

  // ============================================================
  // ATRIBUIÇÃO DE ENDEREÇOS IP (SUBNETTING)
  // ============================================================
  
  NS_LOG_INFO ("Atribuindo endereços IP...");
  
  Ipv4AddressHelper address;
  
  // Rede Backbone: 10.1.1.0/24
  address.SetBase ("10.1.1.0", "255.255.255.0");
  Ipv4InterfaceContainer ifServidorCore = address.Assign (devServidorCore);
  
  // Rede Departamental UTI: 10.1.2.0/24
  address.SetBase ("10.1.2.0", "255.255.255.0");
  Ipv4InterfaceContainer ifCoreUTI = address.Assign (devCoreUTI);
  
  // Rede Departamental Pronto Socorro: 10.1.3.0/24
  address.SetBase ("10.1.3.0", "255.255.255.0");
  Ipv4InterfaceContainer ifCorePS = address.Assign (devCorePS);
  
  // Rede Departamental Administrativa: 10.1.4.0/24
  address.SetBase ("10.1.4.0", "255.255.255.0");
  Ipv4InterfaceContainer ifCoreAdmin = address.Assign (devCoreAdmin);
  
  // Sub-rede Monitores UTI: 10.2.1.0/24
  address.SetBase ("10.2.1.0", "255.255.255.0");
  std::vector<Ipv4InterfaceContainer> ifMonitoresUTI;
  for (uint32_t i = 0; i < nMonitoresUTI; ++i)
    {
      Ipv4InterfaceContainer iface = address.Assign (devMonitoresUTI[i]);
      ifMonitoresUTI.push_back(iface);
      address.NewNetwork(); // Nova sub-rede para cada enlace
    }
  
  // Sub-rede Monitores Pronto Socorro: 10.2.10.0/24
  address.SetBase ("10.2.10.0", "255.255.255.0");
  std::vector<Ipv4InterfaceContainer> ifMonitoresPS;
  for (uint32_t i = 0; i < nMonitoresProntoSocorro; ++i)
    {
      Ipv4InterfaceContainer iface = address.Assign (devMonitoresPS[i]);
      ifMonitoresPS.push_back(iface);
      address.NewNetwork();
    }
  
  // Sub-rede Workstations: 10.2.20.0/24
  address.SetBase ("10.2.20.0", "255.255.255.0");
  std::vector<Ipv4InterfaceContainer> ifWorkstations;
  for (uint32_t i = 0; i < nWorkstations; ++i)
    {
      Ipv4InterfaceContainer iface = address.Assign (devWorkstations[i]);
      ifWorkstations.push_back(iface);
      address.NewNetwork();
    }
  
  // Sub-rede Servidor DB: 10.2.30.0/24
  address.SetBase ("10.2.30.0", "255.255.255.0");
  Ipv4InterfaceContainer ifDB = address.Assign (devDB);
  
  // Populando tabelas de roteamento
  Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

  // ============================================================
  // CONFIGURAÇÃO DAS APLICAÇÕES E TRÁFEGO
  // ============================================================
  
  NS_LOG_INFO ("Configurando aplicações de rede...");
  
  // ---------------------------------------------------------
  // TRÁFEGO 1: Monitoramento em Tempo Real (UDP - CBR)
  // Monitores de pacientes enviam dados contínuos de sinais vitais
  // para o servidor central (tráfego crítico)
  // ---------------------------------------------------------
  
  uint16_t portMonitoramento = 9; // Porta para monitoramento
  
  // Servidor que recebe dados de monitoramento no Servidor Central
  UdpEchoServerHelper echoServer (portMonitoramento);
  ApplicationContainer serverApps = echoServer.Install (servidorCentral.Get (0));
  serverApps.Start (Seconds (1.0));
  serverApps.Stop (Seconds (simulationTime));
  
  // Clientes: Monitores da UTI enviando dados a cada 0.1s (10Hz - frequência típica)
  for (uint32_t i = 0; i < nMonitoresUTI; ++i)
    {
      UdpEchoClientHelper echoClient (ifServidorCore.GetAddress (0), portMonitoramento);
      echoClient.SetAttribute ("MaxPackets", UintegerValue (1000));
      echoClient.SetAttribute ("Interval", TimeValue (Seconds (0.1))); // 10 pacotes/segundo
      echoClient.SetAttribute ("PacketSize", UintegerValue (512)); // 512 bytes (dados vitais)
      
      ApplicationContainer clientApps = echoClient.Install (monitoresUTI.Get (i));
      clientApps.Start (Seconds (2.0 + i * 0.1)); // Início escalonado
      clientApps.Stop (Seconds (simulationTime));
    }
  
  // Clientes: Monitores do Pronto Socorro
  for (uint32_t i = 0; i < nMonitoresProntoSocorro; ++i)
    {
      UdpEchoClientHelper echoClient (ifServidorCore.GetAddress (0), portMonitoramento);
      echoClient.SetAttribute ("MaxPackets", UintegerValue (1000));
      echoClient.SetAttribute ("Interval", TimeValue (Seconds (0.1)));
      echoClient.SetAttribute ("PacketSize", UintegerValue (512));
      
      ApplicationContainer clientApps = echoClient.Install (monitoresProntoSocorro.Get (i));
      clientApps.Start (Seconds (2.5 + i * 0.1));
      clientApps.Stop (Seconds (simulationTime));
    }
  
  // ---------------------------------------------------------
  // TRÁFEGO 2: Transferência de Arquivos (TCP - FTP Simulated)
  // Workstations acessam prontuários e imagens do servidor de BD
  // ---------------------------------------------------------
  
  uint16_t portFTP = 21;
  
  // Servidor FTP no Servidor de Banco de Dados
  Address dbAddress (InetSocketAddress (ifDB.GetAddress (1), portFTP));
  
  // Criando aplicação Bulk Send (simula FTP) nas Workstations
  for (uint32_t i = 0; i < nWorkstations; ++i)
    {
      BulkSendHelper source ("ns3::TcpSocketFactory", dbAddress);
      source.SetAttribute ("MaxBytes", UintegerValue (5000000)); // 5 MB de transferência
      
      ApplicationContainer sourceApps = source.Install (workstations.Get (i));
      sourceApps.Start (Seconds (10.0 + i * 5.0)); // Transferências em momentos diferentes
      sourceApps.Stop (Seconds (simulationTime - 5.0));
    }
  
  // Receptor (Sink) no servidor DB
  PacketSinkHelper sink ("ns3::TcpSocketFactory", 
                         InetSocketAddress (Ipv4Address::GetAny (), portFTP));
  ApplicationContainer sinkApps = sink.Install (servidorDB.Get (0));
  sinkApps.Start (Seconds (0.0));
  sinkApps.Stop (Seconds (simulationTime));
  
  // ---------------------------------------------------------
  // TRÁFEGO 3: Backup de Dados (TCP - Alta Volume)
  // Servidor Central faz backup periódico no Servidor DB
  // ---------------------------------------------------------
  
  uint16_t portBackup = 8080;
  Address backupAddress (InetSocketAddress (ifDB.GetAddress (1), portBackup));
  
  BulkSendHelper backup ("ns3::TcpSocketFactory", backupAddress);
  backup.SetAttribute ("MaxBytes", UintegerValue (10000000)); // 10 MB de backup
  
  ApplicationContainer backupApps = backup.Install (servidorCentral.Get (0));
  backupApps.Start (Seconds (30.0)); // Backup inicia aos 30s
  backupApps.Stop (Seconds (simulationTime - 5.0));
  
  PacketSinkHelper backupSink ("ns3::TcpSocketFactory", 
                               InetSocketAddress (Ipv4Address::GetAny (), portBackup));
  ApplicationContainer backupSinkApps = backupSink.Install (servidorDB.Get (0));
  backupSinkApps.Start (Seconds (0.0));
  backupSinkApps.Stop (Seconds (simulationTime));

  // ============================================================
  // MÉTRICAS E ANÁLISE DE DESEMPENHO - FLOW MONITOR
  // ============================================================
  
  NS_LOG_INFO ("Instalando Flow Monitor para análise de desempenho...");
  
  FlowMonitorHelper flowmon;
  Ptr<FlowMonitor> monitor = flowmon.InstallAll ();

  // ============================================================
  // EXECUÇÃO DA SIMULAÇÃO
  // ============================================================
  
  NS_LOG_INFO ("Iniciando simulação...");
  
  Simulator::Stop (Seconds (simulationTime));
  Simulator::Run ();
  
  // ============================================================
  // COLETA E EXIBIÇÃO DAS MÉTRICAS
  // ============================================================
  
  NS_LOG_INFO ("Coletando métricas de desempenho...");
  
  monitor->CheckForLostPackets ();
  Ptr<Ipv4FlowClassifier> classifier = DynamicCast<Ipv4FlowClassifier> (flowmon.GetClassifier ());
  std::map<FlowId, FlowMonitor::FlowStats> stats = monitor->GetFlowStats ();
  
  std::cout << "\n========================================" << std::endl;
  std::cout << "RELATÓRIO DE ANÁLISE DE DESEMPENHO" << std::endl;
  std::cout << "========================================\n" << std::endl;
  
  double totalThroughput = 0.0;
  uint64_t totalTxPackets = 0;
  uint64_t totalRxPackets = 0;
  uint64_t totalLostPackets = 0;
  double totalDelay = 0.0;
  uint32_t flowCount = 0;
  
  for (std::map<FlowId, FlowMonitor::FlowStats>::const_iterator i = stats.begin (); 
       i != stats.end (); ++i)
    {
      Ipv4FlowClassifier::FiveTuple t = classifier->FindFlow (i->first);
      
      std::cout << "Fluxo " << i->first << " (" << t.sourceAddress << " -> " 
                << t.destinationAddress << ")" << std::endl;
      std::cout << "  Protocolo: " << (int)t.protocol << std::endl;
      std::cout << "  Pacotes Transmitidos: " << i->second.txPackets << std::endl;
      std::cout << "  Pacotes Recebidos: " << i->second.rxPackets << std::endl;
      std::cout << "  Pacotes Perdidos: " << i->second.lostPackets << std::endl;
      
      if (i->second.rxPackets > 0)
        {
          double throughput = i->second.rxBytes * 8.0 / 
                              (i->second.timeLastRxPacket.GetSeconds() - 
                               i->second.timeFirstTxPacket.GetSeconds()) / 1024;
          double avgDelay = i->second.delaySum.GetSeconds() / i->second.rxPackets * 1000;
          
          std::cout << "  Throughput: " << throughput << " Kbps" << std::endl;
          std::cout << "  Atraso Médio: " << avgDelay << " ms" << std::endl;
          
          totalThroughput += throughput;
          totalDelay += avgDelay;
          flowCount++;
        }
      
      totalTxPackets += i->second.txPackets;
      totalRxPackets += i->second.rxPackets;
      totalLostPackets += i->second.lostPackets;
      
      std::cout << "----------------------------------------" << std::endl;
    }
  
  // Estatísticas gerais
  std::cout << "\n=======================================" << std::endl;
  std::cout << "ESTATÍSTICAS GERAIS DA REDE" << std::endl;
  std::cout << "=======================================" << std::endl;
  std::cout << "Total de Fluxos: " << stats.size() << std::endl;
  std::cout << "Total de Pacotes Transmitidos: " << totalTxPackets << std::endl;
  std::cout << "Total de Pacotes Recebidos: " << totalRxPackets << std::endl;
  std::cout << "Total de Pacotes Perdidos: " << totalLostPackets << std::endl;
  
  if (totalTxPackets > 0)
    {
      double packetDeliveryRatio = (double)totalRxPackets / totalTxPackets * 100;
      std::cout << "Taxa de Entrega de Pacotes: " << packetDeliveryRatio << "%" << std::endl;
    }
  
  if (flowCount > 0)
    {
      std::cout << "Throughput Médio: " << totalThroughput / flowCount << " Kbps" << std::endl;
      std::cout << "Atraso Médio: " << totalDelay / flowCount << " ms" << std::endl;
    }
  
  std::cout << "=======================================" << std::endl;
  
  // Salvar estatísticas em arquivo XML
  monitor->SerializeToXmlFile ("hospital-network-flowmon.xml", true, true);
  
  NS_LOG_INFO ("Simulação concluída!");
  
  Simulator::Destroy ();
  return 0;
}
