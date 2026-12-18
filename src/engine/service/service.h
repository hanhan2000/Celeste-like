#pragma once

class ServiceHost;

class Service {
public:
  virtual ~Service() = default;

  virtual bool initialize(ServiceHost &host) { return true; }

  virtual void shutdown() {}
};
